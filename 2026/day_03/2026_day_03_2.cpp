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

  constexpr size_t nbSquares() const {
    const size_t nbLines = perLine.size();
    const size_t nbCols = lineContent.front().size();
    size_t sum{0};
    for (auto const topLineIdx : std::views::iota(size_t{0}, nbLines)) {
      auto const &topLine = perLine[topLineIdx];
      for (auto candidate : topLine) {
        for (auto bottomLineIdx : std::views::iota(
                 topLineIdx, std::min(topLineIdx + nbCols, nbLines))) {
          auto const &bottomLine = perLine[bottomLineIdx];
          for (auto rightCandidate :
               bottomLine |
                   std::views::filter([candidate](size_t possibleCandidate) {
                     return possibleCandidate > candidate;
                   })) {
            auto const distX = rightCandidate - candidate;
            auto const distY = bottomLineIdx - topLineIdx;
            auto const totalDistY = distX + distY;
            if (topLineIdx + totalDistY >= nbLines)
              continue;
            if (distY > candidate)
              continue;
            auto const leftX = candidate - distY;
            auto const leftY = topLineIdx + distX;
            if (!lineContent[leftY][leftX])
              continue;
            auto const bottomX = leftX + distX;
            auto const bottomY = leftY + distY;
            if (!lineContent[bottomY][bottomX])
              continue;
            sum += 1;
          }
        }
      }
    }
    return sum;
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
  std::println("NB square: {}", fi.nbSquares());
  return 0;
};
