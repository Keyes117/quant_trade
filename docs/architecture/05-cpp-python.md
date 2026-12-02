# C++ 内核与 Python 辅助

对标 WonderTrader（C++ 核心 + wtpy）和 Hikyuu：高性能放在编译语言里，生产力放在 Python 里。决策见 [ADR 0004](../adr/0004-cpp-python.md)。

## 分层

```text
┌─────────────────────────────────────────────┐
│  Python：research / notebooks / CLI / 配置   │
│  strategies/*.py（CTA、选股、组合研究）        │
└────────────────────┬────────────────────────┘
                     │ pybind11（短临界区，持 GIL）
┌────────────────────▼────────────────────────┐
│  C++ kernel thread（无 GIL）                 │
│  Clock · Bus · Cache · Data · Risk · OMS     │
│  Matcher · WAL · 定点账本                    │
└───────┬──────────────────────────┬──────────┘
        │ 有界队列                  │ 有界队列
   DataAdapter IO              ExecutionAdapter IO
```

| 放在 C++ | 放在 Python |
| --- | --- |
| 时钟、总线、FSM、定点 Money | 策略生命周期胶水、超参 |
| 行情 Cache、校验、WAL | 数据源 SDK、下载、清洗作业 |
| 风控规则执行、流控计数 | 风控参数 YAML、合规报告 |
| OMS 状态机、撮合、滑点/费率模型 | 券商 REST 原型、运维脚本 |
| 可选：C++ Strategy（L2/L3） | 默认：Python Strategy（L1） |
| 指标原子量 | Prometheus HTTP、Grafana、structlog |

## 绑定规则

1. 扩展模块只有一个：`quant_trade_native`。`import quant_trade.core` 转调它。
2. 跨语言只传 POD、定点整数、字符串 ID、只读 buffer。禁止把 `pandas.DataFrame` 传进内核。
3. 适配器线程 `gil_scoped_release`；策略 `on_bar` 在内核线程回调时持 GIL，回调必须短。
4. 同一份 C++ 库链到回测可执行文件和 live 节点，Python 只是其中一种宿主。

## 延迟怎么用上 C++ 的特点

- **零额外拷贝**：行情 Frame 进内核后策略读引用或小结构拷贝，不经过 Python dict。
- **预分配**：订单、事件槽位启动时定容。
- **单线程内核**：无锁状态机，柜台线程只写队列。
- **Python 可选**：L2 把策略换成 C++ 虚函数，总线和风控不用改。

v0 不追求 200ns。v0 追求的是：路径已经在 C++ 里，以后优化的是同一份代码，而不是换语言重写。
