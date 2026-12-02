# 可观测性与高可用

## 指标清单（v0 必须有）

| 名称 | 类型 | 含义 |
| --- | --- | --- |
| `qt_heartbeat` | gauge | 1=活 |
| `qt_component_state` | gauge | 按组件编码状态 |
| `qt_event_queue_depth` | gauge | 内核队列 |
| `qt_md_lag_ms` | histogram | 行情事件时延 |
| `qt_order_roundtrip_ms` | histogram | intent 到 ACK |
| `qt_orders_total` | counter | 按 venue/result |
| `qt_risk_denied_total` | counter | 按规则 |
| `qt_reconcile_diff` | gauge | 对账差额笔数 |
| `qt_pnl_day` | gauge | 当日盈亏 |
| `qt_gross_exposure` | gauge | 毛敞口 |

## 日志

JSON 一行一条。禁止把整本订单簿打进 INFO。DEBUG 才允许行情逐笔。

## 追踪

`trace_id` 在 `OrderIntent` 创建时生成，传到适配器。回报必须带回。Grafana 用 Tempo/Jaeger 皆可，v0 先打到 OTLP。

## 告警（建议）

- 心跳丢失 5s
- 对账 diff > 0 持续 30s
- 拒单率 1 分钟内 > 阈值
- 组件进入 FAULTED
- 日亏损触及 80% 限额（预警）与 100%（熔断）

## 高可用设计

**RPO**：WAL 同步刷盘前的内存事件可能丢。v0 接受“最多丢失未落盘的数毫秒事件”，live 靠柜台对账补齐订单，不靠内存猜。

**RTO**：守护进程秒级拉起 + 对账。不对双主。

**隔离**：

- 研究作业打满 CPU 不影响交易机
- 单个策略 try/except 隔离
- 离合器可一键停执行

**备份**：

- 配置与风控参数进 git（不含秘密）
- WAL 与成交日报每日拷贝到 `data/warehouse`
- Grafana 仪表盘 JSON 进 `configs/grafana`

## 本地观测栈

`deploy/docker/docker-compose.yml` 提供 Redis、QuestDB、Prometheus、Grafana。交易进程尚未暴露 9108 时，Prometheus scrape 会失败，这是预期。M3 起节点启动即 exporter。
