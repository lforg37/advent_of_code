#include "utils/geometry.hpp"
#include "utils/indexer.hpp"
#include "utils/io.hpp"
#include "utils/parser.hpp"
#include "utils/visitor.hpp"
#include <cassert>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

// Dead end, would need to extend also midpoint etc so really annoying
namespace {

class ShovelExplorer {
private:
  using node_id_t = utils::InternalID;
  struct KnownCoords {
    utils::Point coords;
  };

  struct Between {
    node_id_t first;
    node_id_t second;
  };

  struct RelativeTo {
    struct RelativeAnchor {
      node_id_t anchor;
      utils::Displacement displacement;
    };
    std::vector<RelativeAnchor> anchors;
  };

  using coord_t = std::variant<KnownCoords, Between, RelativeTo>;
  using node_t = std::optional<coord_t>;
  utils::GraphIndexer<std::string, node_t> graph;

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
      graph.createOrUpdateNode(std::string{ID},
                               KnownCoords{utils::Point{xCoord, yCoord}});
    };
    auto parseRelative = [this](std::string_view ID, utils::Parser &parser) {
      auto xDisp = parser.getSignedInt();
      parser.eat(',');
      auto yDisp = parser.getSignedInt();
      std::ignore = parser.drop(6); // drop from
      auto curId = graph.getOrCreateWithValue(std::string{ID}, std::nullopt);
      auto targetId =
          graph.getOrCreateWithValue(std::string{parser.word()}, std::nullopt);
      auto &curNode = graph.getNodeFor(curId);
      auto &targetNode = graph.getNodeFor(targetId);
      auto updateRelOrUnsetNode = [](node_t &node, utils::InternalID anchorId,
                                     utils::Displacement disp) {
        if (!node) {
          node = RelativeTo{{RelativeTo::RelativeAnchor{anchorId, disp}}};
        } else if (RelativeTo *curRelativeHolder =
                       std::get_if<RelativeTo>(&node.value())) {
          curRelativeHolder->anchors.push_back(
              RelativeTo::RelativeAnchor{anchorId, disp});
        }
      };
      updateRelOrUnsetNode(curNode, targetId, {xDisp, yDisp});
      updateRelOrUnsetNode(targetNode, curId, {-xDisp, -yDisp});
    };
    auto parseBetween = [this](std::string_view ID, utils::Parser &parser) {
      std::ignore = parser.drop(8); // drop between
      auto anchor0 =
          graph.getOrCreateWithValue(std::string{parser.word()}, std::nullopt);
      std::ignore = parser.drop(5); // drop and
      auto anchor1 =
          graph.getOrCreateWithValue(std::string{parser.word()}, std::nullopt);
      graph.createOrUpdateNode(std::string{ID}, Between{anchor0, anchor1});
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
  std::optional<utils::Point> getCoordinateFor(std::string const &name) {
    auto id = graph.getIdFor(name);
    if (!id) {
      return std::nullopt;
    }
    auto explorationIndex = graph.getExplorationIndex();
    std::vector<utils::ExplorationIndex::VisitRAII> explorationStack;
    explorationStack.emplace_back(explorationIndex.visit(id.value()));
    auto coordsIfKnown =
        [this](utils::InternalID id) -> std::optional<KnownCoords> {
      auto node = graph.getNodeFor(id);
      if (node && std::holds_alternative<KnownCoords>(*node))
        return std::get<KnownCoords>(*node);
      return std::nullopt;
    };
    while (!explorationStack.empty()) {
      auto &top = graph.getNodeFor(explorationStack.back().id());
      if (!top) {
        std::println("INVALID NODE");
        return std::nullopt;
      }
      std::visit(
          utils::Visitor{
              [&explorationStack](KnownCoords) { explorationStack.pop_back(); },
              [&explorationStack, &coordsIfKnown, &top,
               &explorationIndex](RelativeTo rt) {
                for (auto const &anchor : rt.anchors) {
                  auto nodeId = anchor.anchor;
                  auto anchorCoord = coordsIfKnown(nodeId);
                  if (anchorCoord.has_value()) {
                    auto val = anchorCoord.value().coords;
                    auto newX = val.x() + anchor.displacement.dx();
                    auto newY = val.y() + anchor.displacement.dy();
                    top = KnownCoords{utils::Point{newX, newY}};
                    explorationStack.pop_back();
                  } else if (explorationIndex.getStateFor(nodeId) ==
                             utils::VisitState::UNVISITED) {
                    explorationStack.emplace_back(
                        explorationIndex.visit(nodeId));
                  }
                }
              },
              [&explorationStack, &coordsIfKnown, &top,
               &explorationIndex](Between bt) {
                auto coordA0 = coordsIfKnown(bt.first);
                if (!coordA0) {
                  explorationStack.emplace_back(
                      explorationIndex.visit(bt.first));
                  return;
                }
                auto coordA1 = coordsIfKnown(bt.second);
                if (!coordA1) {
                  explorationStack.emplace_back(
                      explorationIndex.visit(bt.second));
                  return;
                }
                auto newX = (coordA0->coords.x() + coordA1->coords.x()) / 2;
                auto newY = (coordA0->coords.y() + coordA1->coords.y()) / 2;
                top = KnownCoords{utils::Point{newX, newY}};
                explorationStack.pop_back();
              }},
          *top);
    }
    auto node = graph.getNodeFor(id.value());
    auto coords = std::get<KnownCoords>(*node);
    return coords.coords;
  }
};
} // namespace

int main() {
  ShovelExplorer se{utils::getLines()};
  auto xCoord = se.getCoordinateFor("X");
  std::println("Coordinates: {},{}", xCoord->x(), xCoord->y());
  return 0;
}
