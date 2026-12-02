#include "quant_trade/core/bus.hpp"

namespace quant_trade::core {

void MessageBus::subscribe(std::string topic, EventHandler handler) {
  handlers_[std::move(topic)].push_back(std::move(handler));
}

std::size_t MessageBus::publish(const Event& event) {
  auto it = handlers_.find(event.topic);
  if (it == handlers_.end()) {
    return 0;
  }
  for (const auto& handler : it->second) {
    handler(event);
  }
  return it->second.size();
}

std::uint64_t MessageBus::next_seq() { return ++seq_; }

}  // namespace quant_trade::core
