#include "utils/io.hpp"
#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <optional>
#include <ranges>
#include <string_view>
#include <vector>

struct Machine {
  uint64_t mask;
  // Button i has xor buttons[i] with mask;
  struct Button {
    uint64_t mask{0};
    constexpr bool hasEffectOn(size_t idx) const {
      return mask & uint64_t{1} << idx;
    }
  };
  std::vector<Button> buttons;
  std::vector<size_t> joltages;
  constexpr static Machine from(std::string_view sv) {
    uint64_t mask{0};
    std::vector<Button> buttons;
    for (auto val :
         sv | std::views::drop(1) |
             std::views::take_while([](auto info) { return info != ']'; }) |
             std::views::reverse |
             std::views::transform([](char c) { return uint64_t{c == '#'}; })) {
      mask <<= 1;
      mask |= val;
    }
    for (auto parGroup :
         sv | std::views::drop_while([](char c) { return c != '('; }) |
             std::views::take_while([](auto c) { return c != '{'; }) |
             std::views::split(' ') | std::views::filter([](auto parGroup) {
               return !parGroup.empty();
             })) {
      uint64_t buttonMap{0};
      for (auto val :
           parGroup | std::views::drop(1) |
               std::views::take(parGroup.size() - 2) | std::views::split(',') |
               std::views::transform([](auto view) {
                 uint64_t res{0};
                 std::from_chars(&view[0], &view[0] + view.size(), res);
                 return res;
               })) {
        buttonMap |= uint64_t{1} << val;
      }
      buttons.push_back({buttonMap});
    }
    auto joltage = std::ranges::to<std::vector>(
        sv | std::views::drop_while([](char c) { return c != '{'; }) |
        std::views::drop(1) |
        std::views::take_while([](auto c) { return c != '}'; }) |
        std::views::split(',') |
        std::views::filter([](auto sv) { return !sv.empty(); }) |
        std::views::transform([](auto numGroup) {
          size_t res;
          std::from_chars(&numGroup[0], &numGroup[0] + numGroup.size(), res);
          return res;
        }));

    return {.mask = mask,
            .buttons = std::move(buttons),
            .joltages = std::move(joltage)};
  }
  constexpr size_t getNbClicks() const {
    struct maskCombination {
      size_t nbClicks;
      uint64_t producedMask;
      uint16_t usedSubMasks;
    };

    std::array<maskCombination, 1 << 12> index{maskCombination{0, 0, 0}};
    std::deque<size_t> novelties{};
    novelties.push_back(0);
    while (!novelties.empty()) {
      auto const &candidate = index[novelties.front()];
      novelties.pop_front();
      for (auto const &[idx, buttonMask] : buttons | std::views::enumerate) {
        uint16_t idMask = 1 << idx;
        if (candidate.usedSubMasks & idMask)
          continue;
        auto subMask = candidate.producedMask ^ buttonMask.mask;
        if (subMask && index[subMask].nbClicks == 0) {
          if (subMask == mask)
            return candidate.nbClicks + 1;
          index[subMask] = {.nbClicks = candidate.nbClicks + 1,
                            .producedMask = subMask,
                            .usedSubMasks = static_cast<uint16_t>(
                                candidate.usedSubMasks ^ idMask)};
          novelties.push_back(subMask);
        }
      }
    }
    auto printer = [&index](size_t i) {
      auto const &pattern = index[i];
      std::cout << std::format(
          "Pattern {0} ({0:b}) : needs button {1:b} (needs {2} clicks)\n",
          pattern.producedMask, pattern.usedSubMasks, pattern.nbClicks);
    };
    printer(0);
    for (size_t i = 0; i < index.size(); ++i) {
      if (index[i].nbClicks)
        printer(i);
    }
    return -1;
  }

  constexpr size_t getNbClickJoltage() const {

    // struct maskCombination {
    //   size_t nbClicks;
    //   // TODO: could be improved using radix power of 2 with power of two
    //   // established by max target joltage
    //   // Could allow indexing also of bad soluton,
    //   std::vector<size_t> producedJoltage;
    // };

    // struct ButtonEffect {
    //   std::vector<size_t> coeffs;
    //   size_t max;
    // };

    // // Constraint: :
    // // Active in the constraint if true

    // struct ConstraintSet {
    //   struct SolutionExplorer {
    //     struct Violation {
    //       size_t constraintID;
    //       int howMuch;
    //     };

    //     struct Valuation {
    //       std::vector<std::optional<size_t>> values;
    //       std::vector<size_t> orderAdded;
    //       std::vector<size_t> constraintsVal;
    //       std::vector<size_t> indivBounds;
    //       std::vector<std::vector<size_t>> combinations;
    //       std::vector<std::vector<size_t>> indexPerVar;
    //     };
    //     Valuation state;
    //     ConstraintSet const &constraints;
    //     SolutionExplorer(ConstraintSet const &constraints)
    //         : constraints{constraints} {
    //       state.values.resize(constraints.nVars());
    //       state.constraintsVal = constraints.maxVal;
    //       state.combinations = constraints.combinations;
    //       state.indexPerVar = constraints.indexPerVar;
    //       state.indivBounds.reserve(constraints.nVars());
    //       updateMax();
    //     }

    //     size_t maxRemaining() {
    //       return std::reduce(begin(state.constraintsVal),
    //                          end(state.constraintsVal));
    //     }

    //     size_t lowerBound() {
    //       size_t bestRemainingButtonEffect = 1;
    //       for (auto const &[buttonId, buttonEffects] :
    //            state.indexPerVar | std::views::enumerate) {
    //         if (!state.values[buttonId])
    //           bestRemainingButtonEffect =
    //               std::max(buttonEffects.size(), bestRemainingButtonEffect);
    //       }
    //       return maxRemaining() / bestRemainingButtonEffect +
    //              (1 - (maxRemaining() % bestRemainingButtonEffect == 0));
    //     }

    //     auto getIterOrder() {
    //       std::vector<size_t> visitOrder{};
    //       for (auto varIdx : std::views::iota(size_t{0}) |
    //                              std::views::take(constraints.nVars())) {
    //         if (!state.values[varIdx]) {
    //           auto it = std::lower_bound(
    //               begin(visitOrder), end(visitOrder), varIdx,
    //               [&](size_t idxL, size_t idxR) {
    //                 return state.indexPerVar[idxL].size() >
    //                            state.indexPerVar[idxR].size() ||
    //                        (state.indexPerVar[idxL].size() ==
    //                             state.indexPerVar[idxR].size() &&
    //                         state.indivBounds[idxL] >
    //                         state.indivBounds[idxR]);
    //               });
    //           visitOrder.insert(it, varIdx);
    //         }
    //       }
    //       return visitOrder;
    //     }

    //     size_t solve() {
    //       enum struct FrameType { RealFrame, PropagationFrame };
    //       struct IterState {
    //         FrameType frameType;
    //         Valuation iterState;
    //         std::vector<size_t> iterOrder;
    //         size_t iterIdx;
    //       };

    //       enum struct BacktrackResult { CanRetryLowerValue, ShouldTryNextIter
    //       };

    //       std::vector<IterState> memento;
    //       // Bring us to the state we where before we got the violation
    //       auto backTrack = [&](Violation violation) {
    //         auto curVal = state.constraintsVal[violation.constraintID];
    //         auto target = curVal + violation.howMuch;
    //         while (memento.back()
    //                    .iterState.constraintsVal[violation.constraintID] <
    //                target) {
    //           state = memento.back().iterState;
    //           memento.pop_back();
    //         }
    //         // Get the last we added:
    //         auto lastValuated = state.orderAdded.back();
    //         auto lastValuation = *state.values[lastValuated];
    //         if (lastValuation == violation.howMuch) {
    //           // Try next candidate
    //           while (memento.back().iterIdx ==
    //           memento.back().iterOrder.size())
    //             memento.pop_back();
    //           // Here we have "No solution if memento is empty"
    //           return BacktrackResult::ShouldTryNextIter;
    //         }
    //         state = memento.back().iterState;
    //         fixValue(lastValuated, lastValuation - violation.howMuch);
    //         return BacktrackResult::CanRetryLowerValue;
    //       };

    //       auto iterNext = [&]() {
    //         auto &back = memento.back();
    //         auto &idx = back.iterIdx;
    //         auto toTry = back.iterOrder[idx++];
    //         auto res = fixValue(toTry, back.iterState.indivBounds[toTry]);
    //         return res;
    //       };
    //       // size_t worst = maxRemaining();
    //       std::optional<Violation> error{std::nullopt};
    //       for (;;) {
    //         if (error) {
    //           auto backTrackRes = backTrack(*error);
    //           if (backTrackRes == BacktrackResult::CanRetryLowerValue) {
    //             error = std::nullopt;
    //           } else {
    //             error = iterNext();
    //           }
    //           continue;
    //         }
    //         error = fixConstrained();
    //         if (error) {
    //           continue;
    //         }
    //         // Do we have a solution?
    //         bool allSet = std::reduce(begin(state.values), end(state.values),
    //                                   true, std::logical_and<>{});
    //         if (allSet) {
    //           return std::transform_reduce(
    //               begin(state.values), end(state.values), size_t{0},
    //               std::plus<>{}, [](auto const &opt) { return *opt; });
    //         }
    //         memento.emplace_back(IterState{
    //             .iterState = state, .iterOrder = getIterOrder(), .iterIdx =
    //             0});
    //         auto toCheck = memento.back().iterOrder.front();
    //         error = fixValue(toCheck, state.indivBounds[toCheck]);
    //       }
    //     }

    //     std::optional<Violation> fixConstrained() {
    //       bool allFixed{true};
    //       do {
    //         allFixed = true;
    //         for (auto const &[buttonId, maxValue] :
    //              state.indivBounds | std::views::enumerate) {
    //           if (maxValue == 0) {
    //             allFixed = false;
    //             fixValue(buttonId, 0);
    //             break;
    //           }
    //         }
    //         for (auto const &[combId, combination] :
    //              state.combinations | std::views::enumerate) {
    //           if (combination.size() == 1) {
    //             auto requestedVal = state.constraintsVal[combId];
    //             if (requestedVal > state.indivBounds[combination.front()])
    //               return Violation{
    //                   .constraintID = static_cast<size_t>(combId),
    //                   .howMuch = static_cast<int>(
    //                                  state.indivBounds[combination.front()])
    //                                  -
    //                              static_cast<int>(requestedVal)};
    //             auto res = fixValue(combination.front(),
    //             combination.front()); if (res.has_value())
    //               return res;
    //             allFixed = false;
    //             break;
    //           }
    //         }
    //       } while (!allFixed);
    //       return std::nullopt;
    //     }

    //     std::optional<Violation> fixValue(size_t buttonId, size_t value) {
    //       state.values[buttonId] = value;
    //       state.orderAdded.push_back(buttonId);
    //       for (auto varIdx : state.indexPerVar[buttonId]) {
    //         if (value > state.constraintsVal[varIdx]) {
    //           return Violation{.constraintID = varIdx,
    //                            .howMuch = value -
    //                            state.constraintsVal[varIdx]};
    //         }
    //         state.constraintsVal[varIdx] -= value;
    //         std::erase(state.combinations[varIdx], buttonId);
    //       }
    //       std::cout << std::format("Fixing button {} at value {}\n",
    //       buttonId,
    //                                value);
    //       std::cout << std::format("New constraints: {}\nFor values: {}\n",
    //                                state.combinations, state.constraintsVal);
    //       updateMax();
    //       return std::nullopt;
    //     }

    //     void updateMax() {
    //       state.indivBounds.resize(0);
    //       for (auto &index : state.indexPerVar) {
    //         size_t max{std::numeric_limits<size_t>::max()};
    //         for (auto joltId : index) {
    //           max = std::min(state.constraintsVal[joltId], max);
    //         }
    //         state.indivBounds.push_back(max);
    //       }
    //     }
    //   };
    //   std::vector<size_t> maxVal;
    //   std::vector<std::vector<size_t>> combinations;
    //   std::vector<std::vector<size_t>> indexPerVar;
    //   std::vector<size_t> nbVarContrib;
    //   std::vector<size_t> iterOrder{};
    //   ConstraintSet(size_t nbVars, std::vector<size_t> const
    //   &constraintValues)
    //       : maxVal{constraintValues} {
    //     combinations.resize(constraintValues.size());
    //     nbVarContrib.resize(constraintValues.size(), 0);
    //     indexPerVar.resize(nbVars);
    //     iterOrder.resize(nVars());
    //     std::iota(begin(iterOrder), end(iterOrder), size_t{0});
    //     std::sort(begin(iterOrder), end(iterOrder),
    //               [this](size_t first, size_t second) {
    //                 return indexPerVar[first].size() >
    //                        indexPerVar[second].size();
    //               });
    //   }

    //   inline size_t nVars() const { return indexPerVar.size(); }
    //   inline size_t nConstraint() const { return maxVal.size(); }

    //   void addContribution(size_t varId, size_t constraintId) {
    //     combinations[constraintId].push_back(varId);
    //     nbVarContrib[constraintId] += 1;
    //     indexPerVar[varId].push_back(constraintId);
    //   }

    //   size_t solve() const {
    //     SolutionExplorer solExplore{*this};
    //     return solExplore.solve();
    //   }
    // };

    // ConstraintSet constraints{buttons.size(), joltages};
    // for (auto joltId :
    //      std::views::iota(size_t{0}) | std::views::take(joltages.size())) {
    //   for (auto const &[buttonId, button] : buttons | std::views::enumerate)
    //   {
    //     if (button.hasEffectOn(joltId))
    //       constraints.addContribution(buttonId, joltId);
    //   }
    // }

    // return constraints.solve();
  }
};

int main() {
  size_t res{0};
  res = Machine::from(
            "[...#.] (0,2,3,4) (2,3) (0,4) (0,1,2) (1,2,3,4) {7,5,12,7,2}")
            .getNbClickJoltage();
  // for (auto const &machine :
  //      utils::getLines() | std::views::transform(Machine::from))
  //   res += machine.getNbClickJoltage();
  std::cout << std::format("Res: {}\n", res);
  return 0;
}
