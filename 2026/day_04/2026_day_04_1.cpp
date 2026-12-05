#include "utils/io.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <print>
#include <ranges>
#include <string_view>
#include <vector>

using namespace std::literals;

namespace {
static constexpr bool dontCare(char c) { return c == '?'; }

constexpr std::string shortestPattern(std::string_view bc) {
  for (size_t candidateLen : std::views::iota(size_t{1}, bc.size())) {
    auto solution = std::string(candidateLen, '?');
    bool match{true};
    for (auto chunk : bc | std::views::chunk(candidateLen)) {
      for (auto &&[solSym, chunkSym] : std::views::zip(solution, chunk)) {
        if (dontCare(chunkSym))
          continue;
        if (dontCare(solSym)) {
          solSym = chunkSym;
          continue;
        }
        if (solSym != chunkSym) {
          match = false;
          break;
        }
      }
      if (!match)
        break;
    }
    if (match)
      return solution;
  }
  return std::string{bc};
}
} // namespace

int main() {
  auto res = std::ranges::fold_left(
      utils::getLines() | std::views::transform([](std::string_view sv) {
        return shortestPattern(sv).size();
      }),
      size_t{0}, std::plus{});
  std::println("Total instr length: {}", res);
  return 0;
}
