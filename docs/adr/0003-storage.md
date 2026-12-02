# ADR 0003：研究用 Parquet，运行时用 WAL + QuestDB

- 状态：已接受
- 日期：2026-11-20

## 背景

可选存储很多：ArcticDB、DolphinDB、kdb、QuestDB、TDengine、Mongo、mmap journal。许可、运维和语言绑定差异大。

## 决策

- 研究仓库：分区 Parquet（合约/日期），Arrow/Polars 读取。
- 运行时事件：本地 WAL（append-only），接口按可重放设计。
- 监控与即席 SQL：QuestDB。
- 热状态备份：可选 Redis，非必须。
- 不在生产默认依赖 ArcticDB（BSL）和 DolphinDB（商业）。

## 后果

- 没有单系统通吃所有查询。
- WAL 需要自己保证校验和与截断恢复。
- 以后用 mmap journal 替换 WAL 时，策略与 OMS 不用改。
