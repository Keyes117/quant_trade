# 学习结论与本项目决策

把前面的调研收成一张“学什么、不学什么、何时做”。

## 1. 反复出现的设计，全部采纳

1. **事件驱动内核 + 显式时钟**。没有时钟抽象，回测和实盘就会分叉。
2. **端口与适配器**。内核禁止出现 CTP/CCXT/IB 类型。
3. **风控独立于策略**。
4. **信号/目标仓位与执行分离**。
5. **策略单线程，IO 在适配器**。
6. **回测/仿真/实盘同核**。
7. **订单与组件都是状态机**。
8. **研究向量化、交易事件化，两条路**。
9. **PIT 数据与费用/滑点/制度模型显式化**。
10. **可观测性与对账是功能，不是插件彩蛋**。

## 2. 有条件采纳

| 思想 | 条件 |
| --- | --- |
| 纯 C++ 策略（HFT/UFT） | 内核与 Python CTA 闭环可用之后，再实现 native Strategy |
| mmap journal | WAL 接口先稳定，延迟预算进入微秒再替换实现 |
| M+1+N 多账户 | 先单账户 paper，组合盘倍率放在 `portfolio` 接口里预留 |
| Hyperopt / 自动因子 | 有了无泄漏回测和费用模型之后 |
| LLM 策略或 RD-Agent | 只能写研究候选，必须经回测与风控，不能直接 live |
| FIX / Aeron / Disruptor | 有明确柜台或延迟需求再引入 |
| 桌面 GUI | 永远不作为内核依赖 |

## 3. 明确拒绝

- 用 float 双精度做资金和持仓累计。
- 策略里直接下单并 `time.sleep` 当风控。
- 回测引擎和实盘引擎两套订单状态。
- 把 notebook 当作生产调度器。
- 为了星标数量引入 FinRL 环境当撮合器。
- 生产依赖 ArcticDB 的 BSL 而不评估许可。
- 未对账就允许 live 发单。

## 4. 本项目模块来源映射

| 本项目模块 | 主要老师 | 次要老师 |
| --- | --- | --- |
| `core`（C++） | WonderTrader C++ 核心 + Nautilus Kernel/FSM | Kungfu 单线程确定性 |
| `data` | vn.py datafeed + Qlib PIT | WonderTrader 数据伺服 |
| `research` | Qlib workflow | vectorbt、alphalens |
| `strategy` | Nautilus Strategy / vn.py CTA | Jesse 薄 API |
| `portfolio` | LEAN Portfolio Construction | WonderTrader 组合盘、pysystemtrade 风险预算 |
| `risk` | Nautilus RiskEngine | WonderTrader 三层风控 + 离合器 |
| `execution` | vn.py Gateway + 算法单 | Hummingbot connector、LEAN execution model |
| `backtest` | Nautilus / LEAN | rqalpha 市场规则、hftbacktest（仅未来做市） |
| `live` | Nautilus 环境三分 | Freqtrade dry-run |
| `observability` | 行业 OTel/Prom | Freqtrade 运行时干预、Kungfu 回放 |
| `ops` | WonderTrader 调度守护 | LEAN CLI |

## 5. 延迟预算（分层，避免过早优化）

| 层级 | 目标 | 实现 |
| --- | --- | --- |
| L0 研究 | 分钟级到秒级 | Python + Polars，不进内核 |
| L1 中低频交易 | 行情到发单 p99 < 10ms（本机） | C++ 内核 + Python 策略回调 |
| L2 低延迟 | p99 < 100µs | C++ 内核 + C++ 策略，Python 只做配置/监控 |
| L3 极速 | < 1µs | 独立 C++ 进程（UFT 级），不进 Python |

v0 交付 L0 与 L1，接口必须能升到 L2 而不换内核。

## 6. 第一年路线（文档冻结）

**M0** 本仓库：目录、约定、调研、架构。  
**M1** C++ `core`：事件、时钟、总线、FSM、定点金额 + pybind11 暴露。  
**M2** 单标的 bar 回测 + 费用模型 + 报告（C++ 撮合）。  
**M3** 风控引擎 + paper 适配器 + Prometheus 指标。  
**M4** 数据落盘、WAL 回放、对账。  
**M5** 第一个真实市场适配器（先仿真柜台）。  
**M6** 组合盘、多策略合并、离合器与日历调度。
