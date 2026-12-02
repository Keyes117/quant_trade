# 数据、存储、连通与可观测性

## 1. 数据类型

| 类型 | 用途 | 存储建议 |
| --- | --- | --- |
| Tick / Quote / Trade | 实盘、中高频回测 | WAL + QuestDB |
| OHLCV Bar | 投研、CTA | 分区 Parquet |
| L2/L3 订单簿 | 做市、HFT 回测 | 专用列存或压缩二进制，不进通用 SQL |
| 基本面 / 公告 | 因子 | Parquet + PIT 索引 |
| 订单、成交、资金 | 账本与合规 | 关系库或 QuestDB + 不可变事件日志 |
| 特征矩阵 | 模型训练 | Parquet / Arrow，与交易库隔离 |

OpenBB 适合做研究数据总线，不适合做交易真相源。交易只相信自己落地的数据。

## 2. 存储引擎选择

| 引擎 | 优点 | 风险 |
| --- | --- | --- |
| Parquet + Arrow | 研究生态好、便宜、可版本化 | 不适合高并发随机写 |
| QuestDB | 吞吐高、SQL、Grafana 友好 | 运维要单独盘 |
| TDengine | 国内场景多、流计算 | 绑定较深 |
| DolphinDB | 极快、金融函数多 | 商业许可 |
| ArcticDB | 为 DataFrame 时序而生、S3、time travel | **BSL，生产需商业许可** |
| Redis | 热状态、总线备份 | 不是历史库 |
| mmap journal | 延迟与回放一体 | 实现成本高，v1 再做 |

决策见 `docs/adr/0003-storage.md`：研究层 Parquet，运行时 QuestDB + Redis 可选，事件 WAL 自研小模块。

## 3. 连通

- 零售/加密：CCXT 风格的统一 REST/WS 适配器。Hummingbot 证明 connector 标准化能支撑多市场策略。
- 国内期货：CTP 类 API，线程模型必须隔离。
- 机构：FIX（QuickFIX 家族）只在柜台要求时引入。
- IB：`ib_async` + headless Gateway 是当前维护路径。

适配器禁令：策略代码零引用这些 SDK。

## 4. 可观测性：交易系统要什么

普通微服务的 RED 指标不够。交易节点至少要有：

**日志（事件级）**

- 每个意图、风控拒绝、发单、回报、撤单、对账差
- 字段：`strategy_id`, `instrument`, `order_id`, `venue_order_id`, `latency_ns`

**指标**

- 行情到策略回调延迟（p50/p99）
- 策略到风控、风控到网关、网关到 ACK
- 拒单率、撤单率、对账失败次数
- 进程心跳、事件队列深度、丢失心跳
- 账户权益、保证金占用、当日盈亏

**追踪**

- 一条订单从 `intent` 到 `fill` 的 trace_id
- OpenTelemetry 贯穿适配器与内核

**健康与对账**

- `/healthz` 存活，`/readyz` 表示对账完成且风控已加载
- 定时拉柜台成交与本地账本 diff

Freqtrade 用 Telegram 做人工干预，WonderTrader 用 Web 监控做启停。本项目 v0 用 Prometheus/Grafana + 结构化日志；人工离合器通过配置或本地控制口，不上复杂 GUI。

## 5. 高可用手段（从开源系统抽出）

| 手段 | 来源 | 用法 |
| --- | --- | --- |
| 进程隔离 | Kungfu、vn.py RPC | 行情、策略、执行分开，策略崩溃不丢行情 |
| Crash-only + FSM | Nautilus | 异常进程直接退出，由守护拉起，靠 WAL 恢复 |
| 进程守护与日历调度 | WonderTrader | systemd / compose restart + 会话任务 |
| 信号离合器 | WonderTrader | 停执行不停计算 |
| 启动对账 | Nautilus | ready 之前禁止发单 |
| 通道流控 | vn.py / WonderTrader | 合规撤单与频率 |
| 事件落盘回放 | Kungfu | 盘后重放定位 |
| 无单点存储 | ArcticDB 思想 / 对象存储 | 研究数据多副本；交易节点本地 WAL 同步到对象存储 |

v0 不引入多活抢主（双节点同时发单是事故）。采用 **单主交易节点 + 冷备 + 快速拉起**。行情订阅可多副本，发单必须单主。
