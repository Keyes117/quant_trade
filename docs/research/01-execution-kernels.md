# 执行内核深读

本节拆开五个对“交易正确性”影响最大的内核：NautilusTrader、QuantConnect LEAN、vn.py、WonderTrader、Kungfu。

## 1. NautilusTrader：同核 + 端口适配器

来源：[Architecture](https://nautilustrader.io/docs/latest/concepts/architecture/)、GitHub `nautechsystems/nautilus_trader`。

### 结构

内核 `NautilusKernel` 拥有：

- `MessageBus`：发布订阅、请求响应、点对点；live 可外挂 Redis。
- `Cache`：合约、账户、订单、持仓的内存真相，可持久化。
- `DataEngine`：行情订阅与分发。
- `ExecutionEngine`：订单路由、成交、对账。
- `RiskEngine`：字段、余额、数量、名义、reduce-only、速率。
- `Portfolio`：余额、净仓、保证金、已实现/未实现盈亏。
- `Trader`：注册 Actor / Strategy / 执行算法并管生命周期。

环境只有三种：`Backtest`（历史数据 + 模拟成交）、`Sandbox`（真实行情 + 模拟成交）、`Live`（真行情 + 真柜台）。差异在时钟和适配器，不在策略。

### 关键路径

行情：适配器解析 → 通道进入 `DataEngine` → 写入 Cache → 总线按 topic 发布 → 策略 `on_quote`。订单簿走独立维护，不和 quote 同一条 cache-then-publish。

订单：策略 `submit_order` → 风控 → 执行引擎选客户端 → 适配器发单 → 回报事件更新 Cache 与持仓。

### 值得抄的设计

1. **Crash-only + 组件 FSM**。`PRE_INITIALIZED / READY / RUNNING / DEGRADED / FAULTED / STOPPED`，失败停在过渡态，dispose 有明确清理。
2. **单线程核心**。策略回调无锁；适配器异步，内核串行。
3. **对账是一等公民**。`ExecutionManager` 管 live 对账，启动后先对齐再交易。
4. **定点数**。Price/Quantity 用整数精度模式，避免 float 账本。
5. **Rust 内核 + Python 控制面**。性能与策略生产力分开。

### 不直接照搬

- 2.x 仍在快速迭代，API 会破。我们需要更窄的领域模型。
- Redis 外挂总线是可选项，v0 用进程内总线即可。

## 2. QuantConnect LEAN：一切皆可插拔模型

来源：[QuantConnect/Lean](https://github.com/QuantConnect/Lean) README 与官方模块图。

LEAN 把量化过程拆成可替换模型，而不是一个巨大的 `Strategy` 类：

- Universe Selection
- Alpha / Insight
- Portfolio Construction
- Risk Management
- Execution
- Transaction / Fill / Slippage / Fee / Buying Power

这是 QSTrader 教材分层的工业版。C# 引擎保证类型与性能，Python 算法用同一套事件流。CLI 把 research / backtest / optimize / live 做成同一条命令面。

### 值得抄的设计

1. **组合构建与 Alpha 分离**。信号不是仓位，仓位不是订单。
2. **成交、滑点、费率、购买力都是模型**。回测可信度来自这些模型被显式声明。
3. **云地混合**。本地可复现，部署路径标准化。

### 不直接照搬

- 引擎在 C#，和本仓库 Python 优先冲突。学分层，不学运行时。
- 深度绑定 QuantConnect 数据与券商生态，自托管成本高。

## 3. vn.py：插件化国内实盘

来源：[vnpy/vnpy](https://github.com/vnpy/vnpy) README。

最小运行时：

```text
EventEngine  →  MainEngine
                 ├─ Gateway（CTP / IB / XTP / ...）
                 └─ App（CTA、价差、期权、算法单、风控、数据、RPC、Web）
```

事件引擎是总线。Gateway 把柜台差异翻译成统一的 Tick/Order/Trade。App 是功能插件。`vnpy_rpcservice` 把一个进程做成行情与交易路由，多客户端连接，这是国内团队最常用的分布式切分。

数据库适配器从 SQLite 到 QuestDB / DolphinDB / TDengine，说明**存储必须可插拔**。`vnpy.alpha` 直接吸收 Qlib 的 Alpha158 与 ML 工作流，说明国内平台也在把研究栈和交易栈焊起来。

### 值得抄的设计

1. Gateway / App 扩展点清晰，核心保持小。
2. 前端风控作为独立 App，而不是写在策略里。
3. RPC 进程拆分：行情进程稳定，策略进程可多开。
4. 算法单（TWAP、冰山）是执行层能力。

### 不直接照搬

- Qt 桌面盘不是本项目 v0 范围。
- 模块过多，容易变成“能连所有柜台但内核语义松散”。我们先收紧订单状态机。

## 4. WonderTrader：M+1+N 与信号执行分离

来源：[wondertrader/wondertrader](https://github.com/wondertrader/wondertrader) README。

实盘结构是 **M 个策略组合 + 1 个执行器 + N 个交易通道**：

- 策略只设目标仓位，后台合并后执行，避免自成交、降低保证金与手续费。
- 理论持仓独立存储，组合绩效独立核算。
- 同一套组合盘按资金与风险偏好放大到多个账户。
- 引擎分型：CTA（同步、事件+时间）、SEL（异步、宽截面）、HFT（1–2µs）、UFT（<200ns，纯 C++）。
- 风控分三层：组合虚拟资金、通道流量（合规撤单）、账户资金。另有**离合器**：切断信号到执行，策略还可继续空转观察。
- 数据伺服 UDP 广播，1+N；实时 mmap，历史可进 MySQL。
- wtpy 监控服务：日志、理论数据、通道数据、按周调度、进程守护。

### 值得抄的设计

1. 目标仓位合并是多策略同标的的正确方法。
2. 离合器、通道流控、组合级回撤是生产风控，不只是 max loss。
3. 用引擎类型区分“计算很重”和“延迟极低”，不要一个事件循环硬扛选股。
4. 调度与守护是交易系统的一部分，不是运维事后补丁。

## 5. Kungfu：mmap journal 与确定性回放

来源：[功夫架构「非如此不可」](https://www.kungfu-trader.com/index.php/2023/08/23/article5/)、[libkungfu 柜台对接](https://docs.libkungfu.cc/latest/11-broker.html)。

核心不是策略框架，而是 **Yijinjing**：mmap 文件既是 IPC 又是持久化。

- Journal = 逻辑无限队列，切成固定 Page，后台预换页。
- Frame = header + payload，纳秒时间戳。
- MD / BL / TD 分进程。策略单线程，崩溃不影响行情落地和柜台连接。
- 柜台多线程回调一律写入 journal，主线程再处理，容器无锁。
- 因为输入事件全落地，盘后可用同一代码**确定性重放**。作者强调：mmap 的真正价值是“零拷贝的时空转换”，用最小性能代价保存状态，而不是单纯比 FPGA 快。

### 值得抄的设计

1. 热路径事件即日志。故障诊断不靠不完整的应用日志。
2. 策略进程隔离。
3. 把柜台线程模型藏在适配器后，内核保持单线程确定性。

### v0 如何落地而不自造 mmap 数据库

- 领域事件先写 WAL（磁盘 append + 内存队列）。
- 需要纳秒级再引入 journal/mmap。
- 接口按“可重放事件流”设计，存储引擎可替换。

## 内核对比

| 维度 | Nautilus | LEAN | vn.py | WonderTrader | Kungfu |
| --- | --- | --- | --- | --- | --- |
| 同核回测实盘 | 强 | 强 | 中（CTA 模块级） | 强 | 偏实盘，回放强 |
| 插件模型 | Adapter | 研究/组合/执行模型 | Gateway/App | 引擎类型 + 执行单元 | MD/TD 柜台 |
| 风控 | 独立引擎 | 独立模型 | App | 三层 + 离合器 | 账户/柜台侧 |
| 延迟路线 | Rust 内核 | C# | Python | C++ / UFT | mmap C++ |
| 可观测/运维 | Redis/日志 | 云平台 | GUI/RPC | 调度监控 | journal 回放 |
| 最该学 | FSM、对账、总线 | 分层模型 | 插件与 RPC | 仓位合并与 HA | 事件即存储 |

本项目内核以 **WonderTrader 的 C++ 核心 + Python 辅助** 为语言形态，组件图靠近 **Nautilus**（总线、风控、FSM、同核），再叠 **LEAN 的研究分层**、**WonderTrader 的执行与风控**、**Kungfu 的事件落盘与隔离**、**vn.py 的适配器生态**。
