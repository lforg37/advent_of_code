#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <functional>
#include <print>
#include <ranges>
#include <span>
#include <string_view>
#include <utility>

#include "utils/io.hpp"
#include "utils/parser.hpp"

class IDExplorator {
public:
  constexpr void registerId(size_t candidate) { histogram[candidate] += 1; }

  constexpr size_t getSignature() const {
    auto indexes =
        std::views::iota(size_t{0}, size_t{999}) |
        std::views::filter([this](size_t val) { return histogram[val] != 0; }) |
        std::ranges::to<std::vector>();
    std::nth_element(begin(indexes), begin(indexes) + 2, end(indexes),
                     [this](size_t left, size_t right) {
                       return histogram[left] < histogram[right];
                     });
    return std::ranges::fold_left(indexes | std::views::take(3), size_t{1},
                                  std::multiplies<>{});
  }

private:
  // Scroll through file: there's only three digits max on IDs
  using histogram_t = std::array<std::size_t, 1000>;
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
    }() == 193050,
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
