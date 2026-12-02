#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace quant_trade::core {

// 1 unit = 10^-scale of the instrument's display price/qty/money.
// Default scale 8 covers most futures and A-share prices without binary float.
inline constexpr std::int32_t kDefaultScale = 8;
inline constexpr std::int64_t kDefaultScaleFactor = 100'000'000;

struct Scaled {
  std::int64_t units{0};
  std::int32_t scale{kDefaultScale};

  [[nodiscard]] static Scaled from_units(std::int64_t units,
                                         std::int32_t scale = kDefaultScale) {
    return Scaled{units, scale};
  }

  [[nodiscard]] friend constexpr bool operator==(const Scaled& a, const Scaled& b) {
    return a.units == b.units && a.scale == b.scale;
  }
};

using Price = Scaled;
using Quantity = Scaled;
using Money = Scaled;

enum class Mode : std::uint8_t { Backtest, Paper, Sandbox, Live };

enum class Side : std::uint8_t { Buy, Sell };

enum class RiskDecision : std::uint8_t { Allow, Deny, Reduce };

inline void ensure_same_scale(const Scaled& a, const Scaled& b) {
  if (a.scale != b.scale) {
    throw std::invalid_argument("scaled values must share the same scale");
  }
}

[[nodiscard]] inline Scaled add(const Scaled& a, const Scaled& b) {
  ensure_same_scale(a, b);
  return Scaled{a.units + b.units, a.scale};
}

[[nodiscard]] inline std::string_view mode_name(Mode mode) {
  switch (mode) {
    case Mode::Backtest:
      return "backtest";
    case Mode::Paper:
      return "paper";
    case Mode::Sandbox:
      return "sandbox";
    case Mode::Live:
      return "live";
  }
  return "unknown";
}

}  // namespace quant_trade::core
