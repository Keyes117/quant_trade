# ADR 0002：Python 控制面优先，Rust 热路径预留

- 状态：已被取代
- 日期：2026-11-20
- 取代者：[ADR 0004](0004-cpp-python.md)（C++ 内核 + Python 辅助）

## 背景

Nautilus、QUANTAXIS QARS、Hikyuu、WonderTrader 都采用“编译语言内核 + Python 策略/绑定”。纯 Python 难以进入 L2 延迟，但能最快把语义、测试和适配器做对。

## 决策

v0–M4 全部 Python 3.12+。`core` 的类型与总线按“可下沉”来设计：无循环引用、无在回调里乱扔 pandas。当 L1 基准达不到 10ms p99，或需要多市场 tick 回放时，再把 `core` 与撮合用 Rust 重写，Python 经 pyo3 调用。

不在 v0 引入 Cython 与 C++ 混编，避免三条工具链。

## 后果

- 早期不会有纳秒级延迟。
- 招聘与迭代速度优先。
- 需要从第一天避免 float 账本和策略线程 IO，否则将来无法下沉。
