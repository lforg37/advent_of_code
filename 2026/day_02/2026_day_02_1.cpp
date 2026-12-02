#include <algorithm>
#include <cstdint>
#include <iostream>
#include <optional>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>

template <uint8_t Value>
struct WayPointType : std::integral_constant<uint8_t, Value> {};

using Red = WayPointType<0>;
using Orange = WayPointType<1>;
using Yellow = WayPointType<2>;
using Green = WayPointType<3>;
using Blue = WayPointType<4>;
using Violet = WayPointType<5>;

using WayPoint = std::variant<Red, Orange, Yellow, Green, Blue, Violet>;

namespace {

constexpr auto nb_states = std::variant_size_v<WayPoint>;

constexpr std::optional<WayPoint> fromChar(char c) {
  switch (c) {
  case 'r':
    return Red{};
  case 'o':
    return Orange{};
  case 'y':
    return Yellow{};
  case 'g':
    return Green{};
  case 'b':
    return Blue{};
  case 'v':
    return Violet{};
  }
  return std::nullopt;
}

constexpr uint8_t index(WayPoint wp) {
  return std::visit([](auto wp) { return wp(); }, wp);
}

constexpr size_t distance(WayPoint from, WayPoint to) {
  auto from_idx = static_cast<int>(index(from));
  auto to_idx = static_cast<int>(index(to));
  return from_idx == to_idx ? nb_states
                            : (to_idx - from_idx + nb_states) % nb_states;
}

static_assert(distance(Red{}, Red{}) == 6);
static_assert(distance(Red{}, Green{}) == 3);
static_assert(distance(Orange{}, Green{}) == 2);
static_assert(distance(Violet{}, Red{}) == 1);
static_assert(distance(Violet{}, Violet{}) == 6);
static_assert(distance(Blue{}, Yellow{}) == 4);

constexpr std::optional<size_t> compute_distance(std::string_view program) {
  using state_t = std::pair<WayPoint, std::optional<size_t>>;
  state_t init{Red{}, 0};
  return std::ranges::fold_left(
             program | std::views::transform(fromChar), init,
             [](state_t current, std::optional<WayPoint> next) -> state_t {
               if (!current.second.has_value() || !next.has_value())
                 return {current.first, std::nullopt};
               return {next.value(), current.second.value() +
                                         distance(current.first, next.value())};
             })
      .second;
}

static_assert(!compute_distance("ttt").has_value());
static_assert(compute_distance("r") == 6);
static_assert(compute_distance("roygbv") == 11);
static_assert(compute_distance("vbgyor") == 30);
static_assert(compute_distance("vvvvvv") == 35);
} // namespace

int main() {
  std::string program;
  std::getline(std::cin, program);
  auto length = compute_distance(program);
  if (!length) {
    std::println("Invalid program!");
    return -1;
  }

  std::println("Distance: {}", length.value());
  return 0;
};
