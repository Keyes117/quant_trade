# 开源量化交易系统总表

调研日期：2026-11-20。星标来自 GitHub 公开数据与 [awesome-open-source-trading](https://github.com/WallStreetPete/awesome-open-source-trading) 快照，会随时间变化。这里只收录**对系统设计有参考价值**的成熟项目，排除纯策略合集、课程作业和长期失修的玩具仓库。

“成熟”的判定：有清晰模块边界、有回测或实盘路径、有社区或机构使用痕迹、文档能看出架构而不是只有示例脚本。

## 1. 全功能交易平台（投研 + 执行 + 运行时）

| 项目 | 语言 | 约星标 | 定位 | 对本项目的价值 |
| --- | --- | --- | --- | --- |
| [vnpy/vnpy](https://github.com/vnpy/vnpy) | Python | 46k+ | 国内期货/期权/证券一站式平台 | Gateway + EventEngine + App 插件；RPC 分布式；前端风控 |
| [nautechsystems/nautilus_trader](https://github.com/nautechsystems/nautilus_trader) | Rust + Python | 29k+ | 生产级多市场事件内核 | **回测/实盘同核**、MessageBus、RiskEngine、组件 FSM |
| [QuantConnect/Lean](https://github.com/QuantConnect/Lean) | C# + Python | 22k+ | 机构级事件引擎 + 云端 | 插件点：选股、组合、执行、成交模型全部可替换 |
| [wondertrader/wondertrader](https://github.com/wondertrader/wondertrader) | C++ + Python | 6.4k | 机构实盘、多账户、极速 | M+1+N、信号/执行分离、CTA/SEL/HFT/UFT、离合器 |
| [kungfu-origin/kungfu](https://github.com/kungfu-origin/kungfu) | C++ | — | 低延迟执行与纳秒日志 | mmap journal、进程隔离、确定性回放 |
| [QUANTAXIS/QUANTAXIS](https://github.com/QUANTAXIS/QUANTAXIS) | Python + Rust | 11k+ | 数据 + 账户协议 + 微服务 | QIFI 账户协议、零拷贝、调度与消息总线 |
| [StockSharp/StockSharp](https://github.com/StockSharp/StockSharp) | C# | 11k+ | .NET 全功能平台 | 连接器生态与桌面工具，架构参考次之 |
| [OpenByteInc/QuantDinger](https://github.com/OpenByteInc/QuantDinger) | Python | 14k+ | 自托管投研到实盘 OS | 全链路产品化、多租户与审计，工程完整性参考 |
| [fasiondog/hikyuu](https://github.com/fasiondog/hikyuu) | C++ + Python | 3.7k | 高性能回测与策略组合 | C++ 引擎 + Python 策略的绑定方式 |
| [Quantweb3-com/NexusTrader](https://github.com/Quantweb3-com/NexusTrader) | Python | 0.7k | 专业级 Python 平台 | 较新的平台化拆分，作对照 |

## 2. 回测与研究引擎

| 项目 | 语言 | 约星标 | 模型 | 价值 |
| --- | --- | --- | --- | --- |
| [microsoft/qlib](https://github.com/microsoft/qlib) | Python | 50k+ | 向量化 / ML 流水线 | 数据→因子→模型→回测→线上滚动 |
| [mementum/backtrader](https://github.com/mementum/backtrader) | Python | 24k | 事件驱动 | API 教学价值高，上游维护偏慢 |
| [polakowo/vectorbt](https://github.com/polakowo/vectorbt) | Python | 9.9k | 向量化 | 大规模参数扫描 |
| [kernc/backtesting.py](https://github.com/kernc/backtesting.py) | Python | 9.3k | 向量化 | 轻量单标的原型 |
| [ricequant/rqalpha](https://github.com/ricequant/rqalpha) | Python | 6.9k | 事件驱动 | A 股 T+1、涨跌停等制度 |
| [stefan-jansen/zipline-reloaded](https://github.com/stefan-jansen/zipline-reloaded) | Python | 1.9k | 事件 + Pipeline | 截面因子工作流 |
| [mhallsmoore/qstrader](https://github.com/mhallsmoore/qstrader) | Python | 3.5k | 事件驱动 | Alpha / Risk / Portfolio / Execution 分层教材 |
| [edtechre/pybroker](https://github.com/edtechre/pybroker) | Python | 3.7k | 事件 + ML | Walk-forward 与显著性 |
| [pmorissette/bt](https://github.com/pmorissette/bt) | Python | 3.0k | 向量化 | 资产配置与再平衡 |
| [hudson-and-thames/mlfinlab](https://github.com/hudson-and-thames/mlfinlab) | Python | 4.9k | 研究库 | 三重屏障、元标签、无泄漏 CV |
| [hftbacktest](https://github.com/nkaz001/hftbacktest) | Rust | 4.7k | 订单簿回测 | 队列位置与延迟，做市才需要 |

## 3. 加密货币实盘机器人

| 项目 | 语言 | 约星标 | 价值 |
| --- | --- | --- | --- |
| [freqtrade/freqtrade](https://github.com/freqtrade/freqtrade) | Python | 57k+ | Dry-run、Hyperopt、FreqAI、Telegram/Web 运维闭环 |
| [hummingbot/hummingbot](https://github.com/hummingbot/hummingbot) | Python | 21k+ | Connector 标准化、做市与跨所、Executor 积木 |
| [ccxt/ccxt](https://github.com/ccxt/ccxt) | Python/JS | 44k+ | 统一交易所适配层 |
| [jesse-ai/jesse](https://github.com/jesse-ai/jesse) | Python | 8.6k | 加密研究到实盘的平滑路径 |
| [Drakkar-Software/OctoBot](https://github.com/Drakkar-Software/OctoBot) | Python | 6.6k | GUI 驱动的加密机器人 |

## 4. 组合、风险、绩效

| 项目 | 价值 |
| --- | --- |
| [PyPortfolioOpt](https://github.com/PyPortfolioOpt/PyPortfolioOpt) | 均值方差、BL、HRP 入门 |
| [skfolio](https://github.com/skfolio/skfolio) | sklearn 风格组合优化与 CV |
| [Riskfolio-Lib](https://github.com/dcajasn/Riskfolio-Lib) | CVaR 等风险预算 |
| [cvxportfolio](https://github.com/cvxgrp/cvxportfolio) | 多期与冲击成本 |
| [quantstats](https://github.com/ranaroussi/quantstats) | 标准绩效报告 |
| [alphalens-reloaded](https://github.com/stefan-jansen/alphalens-reloaded) | 因子 IC / 分层收益 |
| [pyfolio-reloaded](https://github.com/stefan-jansen/pyfolio-reloaded) | 详细 tearsheet |
| [0xfdf/toraniko](https://github.com/0xfdf/toraniko) | 股票多因子风险模型 |

## 5. 数据、存储、连通

| 项目 | 价值 |
| --- | --- |
| [OpenBB-finance/OpenBB](https://github.com/OpenBB-finance/OpenBB) | 研究数据总线，不是交易引擎 |
| [man-group/ArcticDB](https://github.com/man-group/ArcticDB) | 机构级 DataFrame 存储；生产许可需注意 BSL |
| QuestDB / TDengine / DolphinDB | 高吞吐时序；vn.py 已有适配器可对照 |
| [quickfix/quickfix](https://github.com/quickfix/quickfix) | 机构 FIX 会话 |
| [aeron-io/aeron](https://github.com/aeron-io/aeron) | 超低延迟消息传输 |
| [LMAX-Exchange/disruptor](https://github.com/LMAX-Exchange/disruptor) | 单线程无锁队列思想 |

## 6. 系统化期货与执行参考

| 项目 | 价值 |
| --- | --- |
| [ptrade-inc/pysystemtrade](https://github.com/ptrade-inc/pysystemtrade) | CTA 波动率目标、工具风险预算、IB 实盘纪律 |
| [robaho/go-trader](https://github.com/robaho/go-trader) | 本地撮合器，测 OMS |
| [barter-rs](https://github.com/barter-rs/barter) | 纯 Rust 回测/实盘同构 |

## 分类结论

开源世界自然分成四层，不要用一个框架覆盖全部：

1. **研究加速层**（Qlib、vectorbt）：向量化，求吞吐。
2. **事件交易内核**（Nautilus、Lean、vn.py、WonderTrader、Kungfu）：求状态正确与同核。
3. **连接与执行层**（CCXT、CTP Gateway、FIX、Hummingbot connector）。
4. **运维与观测层**（Freqtrade UI/Telegram、WonderTrader 调度、Prometheus）。

quant_trade 的定位是 **2 为骨架，1/3/4 为可插拔子系统**，而不是再做一个 Freqtrade 或再做一个 Qlib。
