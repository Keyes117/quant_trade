# 投研平台与回测模型

交易内核解决“单子对不对”。投研平台解决“信号从哪来、是否过拟合、组合怎么配”。两者必须分开，又必须能把信号交到内核。

## 1. 向量化 vs 事件驱动

| | 向量化 | 事件驱动 |
| --- | --- | --- |
| 代表 | Qlib、vectorbt、backtesting.py、bt | Nautilus、LEAN、backtrader、rqalpha、zipline-reloaded |
| 速度 | 可扫成千上万组参数 | 慢，但能表达路径依赖 |
| 真实感 | 弱于订单状态、部分成交、队列 | 订单、持仓、资金是一等状态 |
| 适用 | 因子、选股、配置、信号研究 | CTA、套利、期权、任何依赖订单簿或挂单的逻辑 |

本项目同时提供两条入口：

- `research`：DataFrame 进、信号矩阵出。
- `backtest`：把信号或策略类送进同一事件内核。

禁止用向量化回测的收益直接当实盘预期，除非策略真的是日频调仓且费用模型已对齐。

## 2. Qlib：AI 投研流水线

来源：[microsoft/qlib](https://github.com/microsoft/qlib) 与论文 *Qlib: An AI-oriented Quantitative Investment Platform*。

标准链路：

```text
Data (PIT 防未来函数)
  → Features / Dataset
  → Model (LGB / MLP / RL / 论文模型)
  → Signal
  → Portfolio / Order execution 模型
  → Backtest
  → Online serving + 模型滚动
```

要点：

- **Point-in-Time 数据库**是硬需求。成分股变更、复权、财务发布时点错了，IC 再高也是泄漏。
- 研究配置是可序列化 workflow，不是 notebook 旁路脚本。
- 线上服务与自动模型滚动：研究产物必须能变成定时任务。
- RD-Agent 把因子挖掘和模型搜索自动化，但仍然落在 Qlib 的数据与回测纪律上。

vn.py 4.0 的 `vnpy.alpha` 直接吸收 Alpha158，说明这条链路已经被国内实盘平台验证为“研究侧标准件”。

本项目 `research` 包对齐 Qlib 的阶段划分：`dataset` / `model` / `signal` / `lab`，但不把 LightGBM 训练塞进交易进程。

## 3. QSTrader 与 LEAN 的四层

QSTrader 把策略写成：

```text
Alpha → Risk → Portfolio Construction → Execution
```

LEAN 加上 Universe 与 Insight。本项目采用同一语义：

- **Alpha**：预测或规则，输出分数/方向/目标权重草稿。
- **Portfolio**：在约束下变成目标仓位。
- **Risk**：修改或拒绝仓位与订单。
- **Execution**：把仓位差变成订单。

策略类可以很薄：只实现 Alpha。也可以很厚：在 `on_bar` 里直接给目标仓位。但内核始终按四层记账，方便以后把选股和 CTA 放进同一个组合盘。

## 4. 因子验证与绩效

在把信号送去事件回测前，用独立工具做“这个因子有没有预测力”：

- alphalens-reloaded：IC、分层、换手、衰减。
- mlfinlab 思想：三重屏障标签、embargo、combinatorial purged CV。禁止随机 K 折。
- quantstats / pyfolio-reloaded：回测后的标准 tearsheet，不绑死某个引擎。

这些库作为可选依赖，不进核心包。

## 5. 制度细节：rqalpha 的提醒

A 股回测如果忽略 T+1、涨跌停、停牌、最小价差、成交额约束，结果没有工程意义。rqalpha 把这些做成默认撮合规则。本项目的 `backtest` 必须把 **MarketRules** 做成显式模型：每个市场一份，而不是写死在引擎里。

## 6. 加密研究闭环：Freqtrade / Jesse

Freqtrade 的工程优点不在策略，而在闭环：

- `download-data` → `backtesting` → `hyperopt` → `lookahead-analysis` → `dry-run` → `trade`
- 专门检查未来函数和递归指标污染
- Dry-run 是一等模式
- FreqUI / Telegram 让运行时可干预

Jesse 更强调研究代码到实盘代码少改。这与 Nautilus 的同核目标一致，但 Freqtrade 把“防作弊分析”做成了命令，值得在本项目 `scripts/` 里提供同类检查。

## 7. 强化学习：FinRL 放在研究侧

FinRL / TradeMaster 提供交易环境与基线。RL 策略的动作必须翻译成内核意图，并在事件回测里付费、滑点、延迟。不要让 Gym 环境自己“成交”。
