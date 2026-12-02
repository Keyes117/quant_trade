# 目标架构

## 运行时节点

一个 **Trading Node** 是最小可部署单元，对应 Nautilus 的 kernel 实例，实现语言是 **C++**（见 [05-cpp-python.md](05-cpp-python.md)）。

节点内单线程核心循环（C++，无 GIL）：

1. 取下一个事件（历史回放或实时队列）
2. 推进时钟
3. 分发给 Data / Risk / Execution / Strategy
4. 写 Cache 与 WAL
5. 更新指标

节点外：

- 行情适配器进程（可多开）
- 执行适配器进程（与账户绑定，必须单主）
- 研究作业（离线，不在节点内训练模型）
- 监控栈（Prometheus / Grafana / 日志）

## 环境

| 环境 | 数据 | 执行 | 时钟 |
| --- | --- | --- | --- |
| `backtest` | 历史 | 模拟撮合 | 历史 |
| `paper` | 实时 | 本地撮合 | 墙钟 |
| `sandbox` | 实时 | 柜台仿真 | 墙钟 |
| `live` | 实时 | 真实柜台 | 墙钟 |

策略类不知道自己在哪个环境。若必须分支，只允许读 `context.mode` 做日志，不允许改变下单语义。

## 领域对象（v0）

- `InstrumentId`, `Venue`, `AccountId`, `StrategyId`
- `Price`, `Quantity`, `Money`（Decimal 或定点，禁止 float 入账）
- `Quote`, `TradeTick`, `Bar`
- `OrderIntent`, `Order`, `Fill`, `Position`, `AccountState`
- `RiskDecision`（Allow / Deny / Reduce）
- `ComponentState`

订单状态最小集：`INIT → SUBMITTED → ACCEPTED → PARTIAL → FILLED`，以及 `CANCELED / REJECTED / EXPIRED / DENIED`。DENIED 表示风控拦截，从未到柜台。

## 消息主题（约定）

```text
data.quote.{venue}.{instrument}
data.bar.{venue}.{instrument}.{spec}
order.intent.{strategy}
order.command.{venue}
order.event.{order_id}
risk.decision.{order_id}
portfolio.snapshot.{book_id}
health.heartbeat.{node_id}
```

主题名稳定，便于追踪与权限。

## 包职责

### core（C++，`native/`）

时钟、总线、组件 FSM、ID 生成、定点类型。无 IO。Python 侧只有 pybind 封装。

### data

订阅管理、校验（乱序、跳价、缺 K）、落盘、回放游标。不计算因子。

### research

离线。读取 warehouse，输出 signal parquet 或模型文件。可被 `ops` 调度，但不 import `execution`。

### strategy

用户继承的 API：`on_start`, `on_bar`, `on_quote`, `on_order`, `on_fill`, `on_stop`。只能调用 `submit_intent` / `submit_target`。

### portfolio

多策略目标合并、单位资金倍率、理论持仓。输出净目标。

### risk

规则链：价格/数量合法性、名义额、持仓上限、自成交、频率、日亏损、交易开关、离合器。输出 Allow/Deny/Reduce，必打日志。

### execution

OMS 状态机、算法单（先支持 TWAP 与限价）、Venue Adapter 协议。对账逻辑在此包，由 live 启动流程调用。

### backtest

事件源（按时间归并多标的）、撮合器、滑点/费率/涨跌停模型。调用同一个 kernel。

### live

装配 kernel、适配器、健康检查、优雅退出。

### observability

structlog 配置、Prometheus exporter、OTel tracer、队列深度。

### ops

交易日历、会话任务、docker/systemd 示例、发布检查清单。

## 扩展点

实现以下 protocol 即可接入，不必改内核：

- `DataAdapter`
- `ExecutionAdapter`
- `FillModel` / `SlippageModel` / `FeeModel` / `MarketRules`
- `RiskRule`
- `StorageEngine`
- `Strategy`

## 部署拓扑（目标态）

```text
[研究机]  notebooks / research jobs / parquet warehouse
[行情机]  data adapters → UDP/gRPC fanout → trading node cache
[交易机]  单主 trading node（kernel + risk + oms）
[通道机]  execution adapters（可与交易机同机，账户级隔离）
[监控机]  Prometheus Grafana Loki/QuestDB
```

v0 允许全部跑在一台开发机上，但进程边界和接口按上述切开。
