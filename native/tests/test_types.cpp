#include <cstdlib>
#include <iostream>
#include <string_view>

#include "quant_trade/core/bus.hpp"
#include "quant_trade/core/clock.hpp"
#include "quant_trade/core/component.hpp"
#include "quant_trade/core/types.hpp"
#include "quant_trade/version.hpp"

namespace {

void require(bool ok, const char* msg) {
  if (!ok) {
    std::cerr << "FAIL: " << msg << '\n';
    std::exit(1);
  }
}

class DummyComponent final : public quant_trade::core::Component {};

}  // namespace

int main() {
  using namespace quant_trade::core;

  require(std::string_view(QUANT_TRADE_VERSION) == "0.1.0", "version");

  const auto a = Money::from_units(100);
  const auto b = Money::from_units(50);
  require(add(a, b).units == 150, "money add");

  HistoricalClock clock{1'000};
  require(clock.now_ns() == 1'000, "clock start");
  clock.set_ns(2'000);
  require(clock.now_ns() == 2'000, "clock set");

  MessageBus bus;
  int hits = 0;
  bus.subscribe("data.bar.test", [&](const Event&) { ++hits; });
  Event ev;
  ev.seq = bus.next_seq();
  ev.topic = "data.bar.test";
  require(bus.publish(ev) == 1, "publish count");
  require(hits == 1, "handler");

  DummyComponent component;
  require(component.start(), "start");
  require(component.state() == ComponentState::Running, "running");
  require(component.stop(), "stop");
  require(component.state() == ComponentState::Stopped, "stopped");

  std::cout << "native smoke tests ok\n";
  return 0;
}
