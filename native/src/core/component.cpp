#include "quant_trade/core/component.hpp"

namespace quant_trade::core {

bool Component::start() {
  if (state_ != ComponentState::Ready && state_ != ComponentState::Stopped) {
    return false;
  }
  state_ = ComponentState::Starting;
  if (!on_start()) {
    state_ = ComponentState::Faulted;
    return false;
  }
  state_ = ComponentState::Running;
  return true;
}

bool Component::stop() {
  if (state_ != ComponentState::Running && state_ != ComponentState::Degraded) {
    return false;
  }
  state_ = ComponentState::Stopping;
  if (!on_stop()) {
    state_ = ComponentState::Faulted;
    return false;
  }
  state_ = ComponentState::Stopped;
  return true;
}

void Component::fault() { state_ = ComponentState::Faulted; }

}  // namespace quant_trade::core
