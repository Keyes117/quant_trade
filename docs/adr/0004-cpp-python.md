# ADR 0004：C++ 内核 + Python 辅助

- 状态：已接受
- 日期：2026-11-23
- 取代：[ADR 0002](0002-language-split.md)

## 背景

初始化时为了加快语义落地，曾决定 v0 全 Python、热路径预留 Rust。这与项目目标（高性能、对标 WonderTrader / Hikyuu / Kungfu）不一致：国内成熟实盘几乎都是 **C++ 核心 + Python 策略/投研**，而不是事后再翻译一遍内核。

Python 仍不可缺：因子、notebook、配置、运维脚本、多数适配器原型都在这里更快。但不能让事件循环、定点账本、风控、OMS 和撮合先用 Python 写一套再重写。

## 决策

1. **交易内核用 C++20**，代码在 `native/`：时钟、总线、组件 FSM、定点金额、Cache、DataEngine、RiskEngine、OMS、撮合、WAL。
2. **Python 3.12+ 做控制面**：策略 API、研究流水线、配置、CLI、监控导出、部分 IO 适配器。绑定用 **pybind11**，扩展模块名 `quant_trade_native`。
3. **策略默认 Python，热路径可纯 C++**。CTA / 中低频走 Python 回调；HFT / UFT 实现 `native` 里的 `Strategy` 接口，不进 GIL。
4. **不引入 Rust 作为内核语言**，避免 C++ / Rust / Python 三条热路径。第三方库（如 Aeron）按需链接，不改内核语言。
5. 内核线程单线程跑事件；柜台与网络 IO 在适配器线程，经无锁/有界队列进内核。Python 回调只在内核线程、持有 GIL 的短临界区执行。

## 后果

- 从 M1 起 `native/include/quant_trade/core` 是真相源，`src/quant_trade/core` 只做绑定与薄封装。
- 开发机需要 CMake 3.24+ 与 C++20 编译器（MSVC / clang / gcc）。
- 回测与实盘同核自然落在同一份 C++ 库上。
- Python 策略达不到 UFT 延迟；那是刻意分层，不是缺陷。
