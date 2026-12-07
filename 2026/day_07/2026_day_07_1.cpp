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
#include <variant>
#include <vector>

namespace {

class ShovelExplorer {
private:
  using node_id_t = utils::InternalID;
  struct KnownCoords {
    utils::Point coords;
  };

  struct NotYetParsed {};

  struct Between {
    node_id_t first;
    node_id_t second;
  };

  struct RelativeTo {
    node_id_t anchor;
    utils::Displacement displacement;
  };

  using coord_t = std::variant<NotYetParsed, KnownCoords, Between, RelativeTo>;
  utils::GraphIndexer<std::string, coord_t> graph;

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
      auto target = graph.getOrCreateWithValue(std::string{parser.word()},
                                               NotYetParsed{});
      graph.createOrUpdateNode(
          std::string{ID},
          RelativeTo{target, utils::Displacement{xDisp, yDisp}});
    };
    auto parseBetween = [this](std::string_view ID, utils::Parser &parser) {
      std::ignore = parser.drop(8); // drop between
      auto anchor0 = graph.getOrCreateWithValue(std::string{parser.word()},
                                                NotYetParsed{});
      std::ignore = parser.drop(5); // drop and
      auto anchor1 = graph.getOrCreateWithValue(std::string{parser.word()},
                                                NotYetParsed{});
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
    std::vector<utils::InternalID> explorationStack;
    explorationStack.push_back(id.value());
    auto coordsIfKnown =
        [this](utils::InternalID id) -> std::optional<KnownCoords> {
      auto node = graph.getNodeFor(id);
      if (std::holds_alternative<KnownCoords>(node))
        return std::get<KnownCoords>(node);
      return std::nullopt;
    };
    while (!explorationStack.empty()) {
      auto &top = graph.getNodeFor(explorationStack.back());
      std::visit(
          utils::Visitor{
              [&explorationStack](NotYetParsed) {
                std::println("INVALID NODE");
                explorationStack.pop_back();
              },
              [&explorationStack](KnownCoords) { explorationStack.pop_back(); },
              [&explorationStack, &coordsIfKnown, &top](RelativeTo rt) {
                auto nodeId = rt.anchor;
                auto anchorCoord = coordsIfKnown(nodeId);
                if (anchorCoord.has_value()) {
                  auto val = anchorCoord.value().coords;
                  auto newX = val.x() + rt.displacement.dx();
                  auto newY = val.y() + rt.displacement.dy();
                  top = KnownCoords{utils::Point{newX, newY}};
                  explorationStack.pop_back();
                } else {
                  explorationStack.push_back(nodeId);
                }
              },
              [&explorationStack, &coordsIfKnown, &top](Between bt) {
                auto coordA0 = coordsIfKnown(bt.first);
                if (!coordA0) {
                  explorationStack.push_back(bt.first);
                  return;
                }
                auto coordA1 = coordsIfKnown(bt.second);
                if (!coordA1) {
                  explorationStack.push_back(bt.second);
                  return;
                }
                auto newX = (coordA0->coords.x() + coordA1->coords.x()) / 2;
                auto newY = (coordA0->coords.y() + coordA1->coords.y()) / 2;
                top = KnownCoords{utils::Point{newX, newY}};
                explorationStack.pop_back();
              }},
          top);
    }
    auto node = graph.getNodeFor(id.value());
    auto coords = std::get<KnownCoords>(node);
    return coords.coords;
  }
};
} // namespace

int main() {
  ShovelExplorer se{utils::getLines()};
  auto shovelCoord = se.getCoordinateFor("SHOVEL");
  std::println("Coordinates: {},{}", shovelCoord->x(), shovelCoord->y());
  return 0;
}
