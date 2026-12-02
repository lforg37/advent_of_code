#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <iostream>
#include <numeric>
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

constexpr WayPoint fromIdx(size_t index) {
  auto idx = static_cast<uint8_t>(index % nb_states);
  switch (idx) {
  case 0:
    return WayPointType<0>{};
  case 1:
    return WayPointType<1>{};
  case 2:
    return WayPointType<2>{};
  case 3:
    return WayPointType<3>{};
  case 4:
    return WayPointType<4>{};
  default:
    return WayPointType<5>{};
  }
}

class WayPointIndex {
public:
  constexpr WayPointIndex(std::string_view program) : histogram{0} {
    for (auto i :
         program | std::views::transform(fromChar) |
             std::views::transform([](std::optional<WayPoint> wayPoint) {
               return wayPoint.transform(index);
             })) {
      if (i)
        histogram[i.value()] += 1;
    }
  }
  constexpr auto greedyLen() const {
    using iter_state_t = std::pair<WayPoint, size_t>;
    histogram_t hist{histogram};
    size_t total_inst =
        std::ranges::fold_left_first(hist, std::plus<>{}).value();
    auto res = std::ranges::fold_left(
        std::views::iota(size_t{0}, total_inst), iter_state_t{Red{}, 0},
        [&hist](iter_state_t current, size_t) {
          for (size_t i : std::views::iota(size_t{0}, nb_states)) {
            auto candidate_dist = nb_states - i;
            auto candidate_idx =
                (index(current.first) + candidate_dist) % nb_states;
            if (hist[candidate_idx]) {
              hist[candidate_idx] -= 1;
              return iter_state_t{
                  fromIdx(index(current.first) + candidate_dist),
                  current.second + candidate_dist};
            }
          }
          // unreachable;
          return current;
        });
    return res.second;
  }

private:
  using histogram_t = std::array<size_t, nb_states>;
  histogram_t histogram;
};

} // namespace

static_assert(WayPointIndex("vrvbvg").greedyLen() == 33);
static_assert(WayPointIndex("groovyyoyo").greedyLen() == 55);
static_assert(WayPointIndex("roygbvroygbvroygbv").greedyLen() == 103);

int main() {
  std::string program;
  std::getline(std::cin, program);
  std::println("Distance: {}", WayPointIndex{program}.greedyLen());
  return 0;
};
