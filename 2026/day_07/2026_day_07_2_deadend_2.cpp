#include "utils/geometry.hpp"
#include "utils/indexer.hpp"
#include "utils/io.hpp"
#include "utils/parser.hpp"
#include "utils/visitor.hpp"
#include <cassert>
#include <deque>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

// Seems peeling the constraint 1 by 1 is not powerful enough to solve the
// problem.
// No motivation to write linear solver from first principles
namespace {

class ShovelExplorer {
private:
  using node_id_t = utils::InternalID;

  struct MidPoint {
    node_id_t first;
    node_id_t middle;
    node_id_t second;
  };

  struct Displacement {
    node_id_t from;
    node_id_t to;
    utils::Displacement displacement;
  };

  using constraint_t = std::variant<MidPoint, Displacement>;
  std::vector<constraint_t> constraints;
  utils::GraphIndexer<std::string, std::optional<utils::Point>> graph;

public:
  template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>,
                                 std::string_view>
  ShovelExplorer(R source) {
    auto parseExact = [this](std::string_view ID, utils::Parser &parser) {
      std::ignore = parser.drop(3); // drop at
      auto xCoord = parser.getSignedInt();
      std::ignore = parser.eat(',');
      auto yCoord = parser.getSignedInt();
      graph.createOrUpdateNode(std::string{ID}, utils::Point{xCoord, yCoord});
    };
    auto parseRelative = [this](std::string_view ID, utils::Parser &parser) {
      auto xDisp = parser.getSignedInt();
      parser.eat(',');
      auto yDisp = parser.getSignedInt();
      std::ignore = parser.drop(6); // drop from
      auto from =
          graph.getOrCreateWithValue(std::string{parser.word()}, std::nullopt);
      auto to = graph.getOrCreateWithValue(std::string{ID}, std::nullopt);
      constraints.push_back(Displacement{from, to, {xDisp, yDisp}});
    };
    auto parseBetween = [this](std::string_view ID, utils::Parser &parser) {
      std::ignore = parser.drop(8); // drop between
      auto anchor0 =
          graph.getOrCreateWithValue(std::string{parser.word()}, std::nullopt);
      std::ignore = parser.drop(5); // drop and
      auto anchor1 =
          graph.getOrCreateWithValue(std::string{parser.word()}, std::nullopt);
      auto mid = graph.getOrCreateWithValue(std::string{ID}, std::nullopt);
      constraints.push_back(MidPoint{anchor0, mid, anchor1});
    };
    for (auto line : source) {
      utils::Parser p{line};
      auto nodeID = p.word();
      std::ignore = p.drop(4); // drop is
      auto peek = p.peek();
      assert(peek);
      switch (peek.value()) {
      case 'a':
        parseExact(nodeID, p);
        break;
      case 'b':
        parseBetween(nodeID, p);
        break;
      default:
        parseRelative(nodeID, p);
        break;
      }
    }
  }

  auto resolve() {
    // Leaking the ID abstraction because its starting to be late
    std::vector<std::vector<size_t>> nodeIsInvolvedInConstraint{};
    std::vector<std::vector<utils::InternalID>> constraintDependsOn{};
    nodeIsInvolvedInConstraint.resize(graph.size());
    constraintDependsOn.resize(constraints.size());
    auto linkNodeToConstraint = [this, &nodeIsInvolvedInConstraint,
                                 &constraintDependsOn](utils::InternalID id,
                                                       size_t constraintId) {
      auto const &node = graph.getNodeFor(id);
      if (!node) {
        nodeIsInvolvedInConstraint[id.id()].push_back(constraintId);
        constraintDependsOn[constraintId].push_back(id);
      }
    };
    std::deque<size_t> constraintExplorationStack;
    for (auto const &[i, constraint] : constraints | std::views::enumerate) {
      std::visit(utils::Visitor{[&linkNodeToConstraint, i](MidPoint mp) {
                                  linkNodeToConstraint(mp.first, i);
                                  linkNodeToConstraint(mp.second, i);
                                  linkNodeToConstraint(mp.middle, i);
                                },
                                [&linkNodeToConstraint, i](Displacement dis) {
                                  linkNodeToConstraint(dis.from, i);
                                  linkNodeToConstraint(dis.to, i);
                                }},
                 constraint);
      if (constraintDependsOn[i].size() == 1) {
        constraintExplorationStack.push_back(i);
      }
    }
    auto setSolved = [&constraintDependsOn, &nodeIsInvolvedInConstraint,
                      &constraintExplorationStack](utils::InternalID id) {
      for (auto constraintId : nodeIsInvolvedInConstraint[id.id()]) {
        auto &constIdx = constraintDependsOn[constraintId];
        std::erase(constIdx, id);
        if (constIdx.size() == 1)
          constraintExplorationStack.push_back(constraintId);
      }
    };
    while (!constraintExplorationStack.empty()) {
      auto const constraintId = constraintExplorationStack.front();
      constraintExplorationStack.pop_front();
      auto const &constraint = constraints[constraintId];
      std::visit(utils::Visitor{
                     [&setSolved, this](MidPoint mp) {
                       auto &anchor1 = graph.getNodeFor(mp.first);
                       auto &anchor2 = graph.getNodeFor(mp.second);
                       auto &mid = graph.getNodeFor(mp.middle);
                       if (anchor1 && anchor2) {
                         mid = utils::Point{(anchor1->x() + anchor2->x()) / 2,
                                            (anchor1->y() + anchor2->y()) / 2};
                         setSolved(mp.middle);
                         return;
                       }
                       utils::InternalID toUpdate =
                           anchor1 ? mp.second : mp.first;
                       utils::Point knownAnchor =
                           anchor1 ? anchor1.value() : anchor2.value();
                       auto res = *mid + (*mid - knownAnchor);
                       graph.getNodeFor(toUpdate) = res;
                       setSolved(toUpdate);
                     },
                     [&setSolved, this](Displacement dis) {
                       auto &from = graph.getNodeFor(dis.from);
                       auto &to = graph.getNodeFor(dis.to);
                       if (from) {
                         to = *from + dis.displacement;
                         setSolved(dis.to);
                       } else {
                         from = *to + -dis.displacement;
                         setSolved(dis.from);
                       }
                     }},
                 constraint);
    }
  };

  std::optional<utils::Point> getCoordinateFor(std::string id) {
    return graph.getIdFor(id).and_then(
        [this](auto val) { return graph.getNodeFor(val); });
  }
};
} // namespace

int main() {
  ShovelExplorer se{utils::getLines()};
  se.resolve();
  auto shovelCoord = se.getCoordinateFor("X");
  std::println("Coordinates: {},{}", shovelCoord->x(), shovelCoord->y());
  return 0;
}
