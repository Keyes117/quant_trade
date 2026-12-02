#pragma once

#include <cstdint>

namespace quant_trade::core {

enum class ComponentState : std::uint8_t {
  PreInitialized,
  Ready,
  Starting,
  Running,
  Stopping,
  Stopped,
  Degraded,
  Faulted,
  Disposed
};

class Component {
 public:
  virtual ~Component() = default;

  [[nodiscard]] ComponentState state() const { return state_; }

  bool start();
  bool stop();
  void fault();

 protected:
  virtual bool on_start() { return true; }
  virtual bool on_stop() { return true; }

 private:
  ComponentState state_{ComponentState::Ready};
};

}  // namespace quant_trade::core
