#include <pybind11/pybind11.h>

#include "quant_trade/core/clock.hpp"
#include "quant_trade/core/types.hpp"
#include "quant_trade/version.hpp"

namespace py = pybind11;

PYBIND11_MODULE(quant_trade_native, m) {
  m.doc() = "quant_trade C++ kernel bindings";
  m.attr("__version__") = QUANT_TRADE_VERSION;

  py::class_<quant_trade::core::HistoricalClock>(m, "HistoricalClock")
      .def(py::init<quant_trade::core::TimestampNs>(), py::arg("start_ns") = 0)
      .def("now_ns", &quant_trade::core::HistoricalClock::now_ns)
      .def("set_ns", &quant_trade::core::HistoricalClock::set_ns);

  py::enum_<quant_trade::core::Mode>(m, "Mode")
      .value("backtest", quant_trade::core::Mode::Backtest)
      .value("paper", quant_trade::core::Mode::Paper)
      .value("sandbox", quant_trade::core::Mode::Sandbox)
      .value("live", quant_trade::core::Mode::Live);
}
