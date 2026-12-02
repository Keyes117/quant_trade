# AGENTS.md

本仓库是 **quant_trade**：一套从投研、回测、风控、执行到运维监控的结构化量化交易系统。目标是全流程可观测、高性能、高可用，而不是再造一个策略脚本集合。

详细研究结论见 `docs/research/`，目标架构见 `docs/architecture/`。动手写代码前先读这两处。

## 项目目标

1. **结构完整**：覆盖行情采集、清洗存储、因子/模型、策略、组合、风控、OMS/执行、回测/仿真/实盘、调度与监控。
2. **回测实盘同核**：策略、风控、仓位与订单状态机在 backtest / paper / live 共用同一套引擎，只替换时钟、数据和执行适配器。
3. **可监控**：每个关键路径都有日志、指标、追踪和健康检查；成交、持仓、风控拒绝必须可对账。
4. **高性能**：C++ 内核跑事件循环、账本、风控与撮合；Python 只做策略、投研与编排。热路径避免拷贝、锁和 GIL。
5. **高可用**：进程隔离、崩溃只重启、对账恢复、熔断与人工离合器，而不是“挂了再人工重跑”。

## 给 Agent 的工作方式

- 先改文档和接口，再写实现。新增模块必须能在架构图里找到位置。
- 一次只做一个边界清晰的变更。不要把研究平台、执行内核、监控栈混在一个 PR 里。
- 禁止把密钥、券商密码、`.env`、行情付费 token 写入仓库。
- 默认模式是 `paper`。没有用户明确要求时，不要实现或触发真实下单路径。
- 不要为了“看起来完整”复制 vn.py / Lean / Nautilus 的代码。学习其设计，按本仓库的模块边界重写。
- 回测必须可复现：固定数据版本、时钟、随机种子与费用模型。
- 任何改变订单、持仓、资金计算的代码，必须带单测；涉及撮合或对账的，再加集成测试。

## 技术选型（当前冻结）

| 层 | 选择 | 原因 |
| --- | --- | --- |
| 交易内核 | C++20，事件驱动 + 消息总线 | 同核回测/实盘，对标 WonderTrader / Kungfu / Hikyuu |
| 策略与编排 | Python 3.12+（pybind11） | 投研生态、CTA 策略、配置、运维 |
| 极速策略 | 纯 C++ `Strategy` 接口 | 避开 GIL，留给 HFT/UFT |
| 研究加速 | Polars / NumPy 向量化 | 参考 Qlib / vectorbt，不进入交易热路径 |
| 绑定 | pybind11 → `quant_trade_native` | 单一扩展模块，禁止 Cython 再开一条工具链 |
| 时序存储 | Parquet + QuestDB | 研究用列存，实盘用时序库；避开 ArcticDB 生产许可 |
| 状态/总线备份 | Redis（可选） | 参考 Nautilus cache / message bus |
| 可观测性 | OpenTelemetry + Prometheus + Grafana + 结构化日志 | 全流程监控的底盘 |
| 配置 | YAML + pydantic-settings | 环境、账户、风控参数显式化 |

语言分层、存储和内核的决策记录在 `docs/adr/`。

## 目录地图

```text
native/                      C++20 内核（真相源）
  include/quant_trade/       公开头文件
  src/                       内核实现
  bindings/python/           pybind11
  tests/                     C++ 单测
src/quant_trade/             Python 控制面（绑定 + 投研 + 运维）
  core/                      对 native core 的薄封装
  data/ research/ strategy/  采集、因子、策略 API
  portfolio/ risk/           组合与风控的 Python 配置面
  execution/ backtest/ live/ 适配器、回测入口、运行时装配
  observability/ ops/        指标导出、调度脚本
strategies/                  用户策略（默认 Python）
tests/                       Python 单测与集成测试
```

## 核心设计约束

1. **端口与适配器**：内核只认识内部事件（行情、订单、成交、风控拒绝）。券商、数据源、数据库全部是适配器。
2. **信号与执行分离**：策略只输出目标仓位或意图订单；执行器合并、拆单、路由。参考 WonderTrader 的 M+1+N。
3. **风控是独立引擎，不是策略里的 if**：所有实盘/仿真订单必须经过 `RiskEngine`。
4. **单一线程处理策略回调**：策略作者不处理锁。IO 与柜台回调在适配器线程，经总线进入内核线程。参考 Kungfu。
5. **确定性**：相同输入事件序列必须得到相同订单序列。这是回测可信和故障回放的前提。
6. **组件有限状态机**：`READY / RUNNING / DEGRADED / FAULTED / STOPPED`，禁止隐式僵尸进程。
7. **先对账再交易**：live 启动必须先完成订单、成交、持仓、资金对账。

## 编码约定

- C++ 标准 C++20，公开 API 在 `native/include/quant_trade`。账本用定点整数，禁止 `double` 入账。
- 内核热路径：无堆分配（或仅预分配）、无 Python/GIL、无日志格式化。指标用原子计数。
- Python 包名 `quant_trade`，导入路径以 `src/` 为根。新代码必须有类型标注；对外配置用 pydantic。
- 日志用结构化字段：`event`, `instrument`, `order_id`, `strategy_id`, `latency_ns`。
- 禁止在策略里直接调用券商 SDK。
- C++ 测试放 `native/tests/`，Python 测试放 `tests/`。改变订单/持仓/资金语义时两边都要覆盖。

## 安全与合规

- 实盘开关默认关闭。
- 撤单流控、下单频率、最大持仓、最大亏损必须可配置且默认保守。
- 人工离合器：可在不杀策略进程的情况下切断信号到执行的通路。
- 不实现、不讨论绕过交易所或券商风控的方法。

## 当前阶段

仓库处于 **初始化 / 架构冻结** 阶段。下一阶段按顺序实现：

1. `native` core：事件、时钟、总线、组件生命周期、定点金额
2. pybind11 把 core 暴露给 `quant_trade.core`
3. `data`：最小行情模型与存储接口（C++ 模型 + Python 适配器）
4. `backtest`：单标的事件回放（C++ 撮合）
5. `risk` + `execution` 的空适配器
6. 可观测性埋点与 paper runtime

不要跳过 1 去写具体策略或 GUI。不要用 Python 再实现一套并行内核。
