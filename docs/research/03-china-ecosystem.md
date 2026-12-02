# 国内生态与账户协议

国内量化系统和欧美系统最大的差别不是语言，而是 **柜台 API、交易制度、多账户产品化**。

## 1. 柜台与 Gateway

vn.py 和 WonderTrader 覆盖的典型通道：

- 期货：CTP / CTP Mini / Femas / 易盛
- 期权：CTP 期权、各家券商期权柜台
- 股票：XTP、奇点、ATP、OES
- 资管：融航、杰宜斯等
- 海外：IB

共同模式：**每个柜台一个适配器，内部统一成 Tick / Order / Trade / Position / Account**。适配器负责：

- 线程回调转事件
- 委托号映射（柜台 ID ↔ 系统 ID）
- 断线重连与日终重置
- 合约乘数、保证金、手续费静态数据

本项目 `execution` 的 Adapter 接口按这个最小集合设计，第一批不追求连满所有柜台。

## 2. QIFI：跨语言账户快照

QUANTAXIS 的 [QIFI](https://github.com/QUANTAXIS/QUANTAXIS) 把账户、持仓、订单、成交做成一份可增量更新的结构，Python / Rust / C++ 共用。这对多进程 OMS 和监控端很重要：监控不读策略内存，只订账户快照。

本项目内部账户模型应对齐“可序列化快照 + diff”：

- 全量：日初、重启、对账
- 增量：成交、资金进出、持仓变化

不必兼容 QIFI 字段名，但要能无损导出，方便以后对接外部工具。

## 3. 组合盘与多账户

WonderTrader 把“单位组合盘”和“资金账户”拆开：

- 组合盘有单位资金、单位手数、独立理论持仓和独立绩效
- 账户只是执行通道，带自己的倍率与风控
- 多账户并发执行同一目标头寸，追求绩效一致

这比“一个策略进程绑一个期货账户”更接近私募的产品结构。本项目 `portfolio` 使用：

```text
StrategyInstance → Book (理论账本) → NetTarget → AccountRouter → Adapter
```

Book 不是资金账户。Account 才接触柜台。

## 4. 数据落地习惯

国内实盘常见两段：

1. 盘中：mmap / 本地文件 / UDP 分发，保证多个组合看到同一份行情。
2. 盘后：MySQL / Mongo / DolphinDB / QuestDB 做投研库。

Kungfu 把两段合成 journal。vn.py 用 data_recorder App 录 Tick/K 线。

本项目 v0：

- 盘中：进程内 cache + WAL
- 盘后：Parquet 分区（研究）和 QuestDB（监控与高频查询）

## 5. 调度

国内期货有明确的日盘/夜盘。WonderTrader 的监控服务按周配置启动停止，并进程守护。Freqtrade 则是 7x24。

`ops` 必须理解 **交易日历 + 会话（session）**：

- 开盘前：对账、订阅、风控参数加载
- 盘中：心跳、断线、拒单率
- 收盘：平掉不适用的本地状态、落盘、生成日报

没有交易日历的系统，在国内期货上会在夜盘切日时出错。
