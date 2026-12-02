#pragma once

#include <cstdint>

namespace quant_trade::core {

using TimestampNs = std::int64_t;

class Clock {
 public:
  virtual ~Clock() = default;
  [[nodiscard]] virtual TimestampNs now_ns() const = 0;
};

class HistoricalClock final : public Clock {
 public:
  explicit HistoricalClock(TimestampNs start_ns = 0) : now_(start_ns) {}

  [[nodiscard]] TimestampNs now_ns() const override { return now_; }
  void set_ns(TimestampNs ts) { now_ = ts; }

 private:
  TimestampNs now_{0};
};

}  // namespace quant_trade::core
