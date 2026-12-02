#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <functional>
#include <print>
#include <ranges>
#include <string_view>
#include <utility>

#include "utils/io.hpp"
#include "utils/parser.hpp"

class IDExplorator {
public:
  constexpr void registerId(size_t candidate) {
    size_t const origCandidate{candidate};
    size_t count = ++histogram[candidate];
    for (auto &index : bestIndices) {
      if (index == candidate)
        break;
      auto countForIndex = histogram[index];
      if (count > countForIndex || index == origCandidate) {
        std::swap(count, countForIndex);
        std::swap(candidate, index);
        if (candidate == origCandidate)
          break;
      }
    }
  }

  constexpr size_t getSignature() const {
    return std::ranges::fold_left(bestIndices, size_t{1}, std::multiplies<>{});
  }

private:
  // Scroll through file: there's only three digits max on IDs
  using histogram_t = std::array<std::size_t, 1000>;
  // sorted by decreasing freq: bestIndices[0] is the most freq index
  std::array<std::size_t, 3> bestIndices;
  histogram_t histogram = {0};
};

static_assert(
    []() {
      IDExplorator idex{};
      idex.registerId(57);
      idex.registerId(57);
      idex.registerId(55);
      idex.registerId(57);
      idex.registerId(76);
      idex.registerId(78);
      idex.registerId(57);
      idex.registerId(45);
      idex.registerId(43);
      idex.registerId(78);
      idex.registerId(43);
      idex.registerId(76);
      idex.registerId(43);
      idex.registerId(78);
      idex.registerId(57);
      idex.registerId(45);
      idex.registerId(57);
      idex.registerId(76);
      idex.registerId(43);
      idex.registerId(43);
      idex.registerId(76);
      return idex.getSignature();
    }() == 186276,
    "");

int main() {
  IDExplorator idex{};
  std::ranges::for_each(utils::getLines() |
                            std::views::transform([](std::string_view line) {
                              return utils::Parser{line}.getUnsignedInt();
                            }),
                        [&idex](size_t value) { idex.registerId(value); });
  std::println("Signature: {}", idex.getSignature());
};
