# 初始化后如何继续

## 开发机

1. CMake 3.24+ 与 C++20 编译器（Windows 上建议 VS 2022）
2. Python 3.12+
3. `cmake -S native -B native/build && cmake --build native/build --config Release`
4. `ctest --test-dir native/build --output-on-failure`
5. `pip install -e ".[dev]"` 后 `python -m unittest`
6. 可选：`docker compose -f deploy/docker/docker-compose.yml up -d`

## 下一步实现顺序

只按 `AGENTS.md` 的里程碑推进。M1 建议文件：

- `native/include/quant_trade/core/types.hpp` 定点金额（已有骨架）
- `native/src/core/clock.cpp` / `bus.cpp` / `component.cpp`
- `native/bindings/python/module.cpp`
- `src/quant_trade/core` 只做 re-export
- `native/tests/` 与 `tests/unit/` 成对覆盖

## 秘密

复制 `.env.example` 为 `.env`。永远不要提交 `.env`。
