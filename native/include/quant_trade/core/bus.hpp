#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace quant_trade::core {

struct Event {
  std::uint64_t seq{0};
  std::int64_t ts_ns{0};
  std::string topic;
};

using EventHandler = std::function<void(const Event&)>;

class MessageBus {
 public:
  void subscribe(std::string topic, EventHandler handler);
  std::size_t publish(const Event& event);
  [[nodiscard]] std::uint64_t next_seq();

 private:
  std::uint64_t seq_{0};
  std::unordered_map<std::string, std::vector<EventHandler>> handlers_;
};

}  // namespace quant_trade::core
