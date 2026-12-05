#include <algorithm>
#include <cstddef>
#include <iostream>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_set>
#include <variant>
#include <vector>

namespace {

class DigitButton {
public:
  constexpr DigitButton(size_t digit) : digit{digit} {}
  constexpr size_t update(size_t oldVal) const { return oldVal * 10 + digit; }

private:
  size_t digit;
};

class DivButton {
public:
  constexpr DivButton(size_t digit) : digit{digit} {}
  constexpr size_t update(size_t oldVal) const { return oldVal / digit; }

private:
  size_t digit;
};

class MulButton {
public:
  constexpr MulButton(size_t digit) : digit{digit} {}
  constexpr size_t update(size_t oldVal) const { return oldVal * digit; }

private:
  size_t digit;
};

class EditButton {
public:
  EditButton(size_t initialDigit, size_t targetDigit)
      : initialDigit{initialDigit}, targetDigit{targetDigit} {}
  constexpr size_t update(size_t oldVal) const {
    if (oldVal == initialDigit)
      return targetDigit;
    size_t res{0};
    size_t mul{1};
    while (oldVal != 0) {
      auto curDigit = oldVal % 10;
      curDigit = (curDigit == initialDigit) ? targetDigit : curDigit;
      res += mul * curDigit;
      mul *= 10;
      oldVal /= 10;
    }
    return res;
  }

private:
  size_t initialDigit;
  size_t targetDigit;
};

class OctalButton {
public:
  OctalButton() = default;
  constexpr size_t update(size_t oldVal) const {
    size_t res{0};
    size_t mul{1};
    while (oldVal != 0) {
      res += (oldVal % 8) * mul;
      mul *= 10;
      oldVal /= 8;
    }
    return res;
  }
};
using Button =
    std::variant<DigitButton, DivButton, EditButton, MulButton, OctalButton>;
using microwave_menu_t = std::vector<Button>;

constexpr microwave_menu_t fromDescription(std::string_view descr) {
  return descr | std::views::split(' ') |
         std::views::transform([](auto buttonDesc) -> Button {
           auto digitValue = [](char c) {
             return static_cast<size_t>(c - '0');
           };
           switch (buttonDesc[1]) {
           case 'b':
             return DivButton{10};
           case 'o':
             return OctalButton{};
           case '*':
             return MulButton{digitValue(buttonDesc[2])};
           case '/':
             return DivButton{digitValue(buttonDesc[2])};
           default:
             auto digitVal = digitValue(buttonDesc[1]);
             if (buttonDesc.size() == 3)
               return DigitButton{digitVal};
             auto targetVal = digitValue(buttonDesc[4]);
             return EditButton{digitVal, targetVal};
           }
         }) |
         std::ranges::to<std::vector>();
}

constexpr size_t evaluatePress(Button const &bt, size_t oldVal) {
  return std::visit([oldVal](auto const &bt) { return bt.update(oldVal); }, bt);
}

constexpr size_t getSumOfAchievableNumbers(microwave_menu_t const &menu) {
  std::unordered_set<size_t> possibleValues;
  const size_t maxButtonId = menu.size() - 1;
  struct ButtonIdScore {
    size_t buttonId;
    size_t score;
  };
  possibleValues.insert(0);
  std::vector<ButtonIdScore> explorationStack;
  explorationStack.emplace_back(0, 0);
  while (!explorationStack.empty()) {
    auto const curFrame = explorationStack.back();
    auto const &button = menu[curFrame.buttonId];
    auto const curScore = curFrame.score;
    auto nextScore = evaluatePress(button, curScore);
    if (nextScore <= 9999 && !possibleValues.contains(nextScore)) {
      // Score is valid and not explored
      possibleValues.insert(nextScore);
      explorationStack.emplace_back(0, nextScore);
    } else {
      explorationStack.pop_back();
      if (curFrame.buttonId < maxButtonId) {
        explorationStack.emplace_back(curFrame.buttonId + 1, curScore);
      }
    }
  }
  return std::ranges::fold_left_first(possibleValues, std::plus{}).value_or(0);
}
} // namespace

int main() {
  std::string input;
  std::getline(std::cin, input);
  const auto value = getSumOfAchievableNumbers(fromDescription(input));
  std::println("Sum of unique achievable numbers: {}", value);
  return 0;
}
