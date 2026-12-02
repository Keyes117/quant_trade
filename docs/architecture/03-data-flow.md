# 关键数据流

## 1. 行情

```text
Venue WS/API
  → DataAdapter (解析、时间戳、时区)
  → 校验 (单调时间、价格带)
  → DataEngine
       ├─ Cache 最新报价
       ├─ WAL / 时序库
       └─ MessageBus topic
            → Strategy.on_quote/on_bar
            → Portfolio 估值
            → Observability 延迟直方图
```

回测时 DataAdapter 换成 `HistoricalReplay`，事件带历史时间，内核不得读墙钟。

## 2. 研究信号（离线）

```text
warehouse bars/fundamentals
  → PIT join
  → feature expressions
  → model.predict
  → signal parquet (instrument, ts, score)
  → 回测入口转成 Intent 或 TargetWeight
```

在线推理若存在，作为独立服务，策略只消费其推送的 signal 事件，训练作业仍在研究机。

## 3. 订单

```text
Strategy.submit_target / submit_intent
  → Portfolio 合并同标的
  → 生成 OrderIntent
  → RiskEngine
       ├─ Deny  → Order DENIED 事件回策略
       └─ Allow/Reduce
            → OMS 分配 order_id，状态 SUBMITTED
            → ExecutionAdapter
            → Venue
            → 回报 ACCEPTED / REJECTED / FILL
            → Cache Position/Account
            → Strategy.on_fill
            → WAL + metrics
```

任何跳过 RiskEngine 的路径都是 bug。

## 4. 启动 live / paper

```text
load config
  → 组件 PRE_INITIALIZED → READY
  → 连接适配器
  → 对账 订单/成交/持仓/资金
  → 失败：FAULTED，禁止 RUNNING
  → 成功：Risk 加载、离合器检查
  → RUNNING，开始订阅
  → 心跳
```

## 5. 故障

适配器断开：节点 `DEGRADED`，停止新开仓，视配置决定是否撤未成交单。  
策略异常：捕获后该策略 FAULTED，不影响其他策略与行情落盘。  
内核异常：进程退出，守护拉起，WAL 回放恢复本地订单状态，再对账。
