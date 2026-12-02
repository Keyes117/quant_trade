"""Python facade over the C++ kernel.

The event loop, clock, bus and ledger live in ``native/``. This package only
re-exports bindings once ``quant_trade_native`` is built with::

    cmake -S native -B native/build -DQUANT_TRADE_BUILD_PYTHON=ON
"""

from __future__ import annotations

try:
    from quant_trade_native import HistoricalClock, Mode
except ImportError:  # pragma: no cover - extension is optional until M1
    HistoricalClock = None  # type: ignore[misc, assignment]
    Mode = None  # type: ignore[misc, assignment]

__all__ = ["HistoricalClock", "Mode"]
