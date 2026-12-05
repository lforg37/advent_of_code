#include "utils/io.hpp"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <print>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

using namespace std::literals;
namespace {
class ForestIndex {
public:
  template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>,
                                 std::string_view>
  constexpr ForestIndex(R lines) {
    for (auto const &line : lines) {
      auto &curLineIdx = perLine.emplace_back();
      auto &curLine = lineContent.emplace_back();
      curLine = std::ranges::to<std::vector>(
          line |
          std::views::transform([idx = size_t{0}, &curLineIdx](char c) mutable {
            idx += 1;
            if (c == '#') {
              curLineIdx.push_back(idx - 1);
              return true;
            }
            return false;
          }));
    }
  }

  constexpr size_t nbSquare() const {
    const size_t nbLines = perLine.size();
    return std::ranges::fold_left(
        perLine | std::views::enumerate |
            std::views::transform([nbLines, this](auto const &EnumeratedLine) {
              auto const &[idx, lineIndexes] = EnumeratedLine;
              size_t sum{0};
              for (auto [colIdx, left] :
                   lineIndexes | std::views::take(lineIndexes.size() - 1) |
                       std::views::enumerate) {
                for (auto right : lineIndexes | std::views::drop(colIdx + 1)) {
                  size_t dist = right - left;
                  if (idx + dist >= nbLines)
                    continue;
                  auto const &destLine = lineContent[idx + dist];
                  if (destLine[left] && destLine[right])
                    sum += 1;
                }
              }
              return sum;
            }),
        size_t{0}, std::plus{});
  }

private:
  using index_t = std::vector<std::vector<std::size_t>>;
  using content_t = std::vector<std::vector<bool>>;
  index_t perLine;
  content_t lineContent;
};

} // namespace

int main() {
  ForestIndex fi{utils::getLines()};
  std::println("NB square: {}", fi.nbSquare());
  return 0;
};
