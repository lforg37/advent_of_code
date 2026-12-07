#include "utils/geometry.hpp"
#include "utils/indexer.hpp"
#include "utils/io.hpp"
#include "utils/parser.hpp"
#include "utils/visitor.hpp"
#include <cassert>
#include <format>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// Sadly not enough time to explore linear solver writing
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
  std::vector<std::pair<node_id_t, utils::Point>> anchors;
  std::vector<std::string> nodeNames;
  utils::GraphIndexer<std::string, std::optional<utils::Point>> graph;

  void recordName(std::string name, node_id_t id) {
    if (nodeNames.size() <= id.id())
      nodeNames.resize(id.id() + 1);
    nodeNames[id.id()] = std::move(name);
  }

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
      auto id = graph.createOrUpdateNode(std::string{ID},
                                         utils::Point{xCoord, yCoord});
      recordName(std::string{ID}, id);
      anchors.emplace_back(id, utils::Point{xCoord, yCoord});
    };
    auto parseRelative = [this](std::string_view ID, utils::Parser &parser) {
      auto xDisp = parser.getSignedInt();
      parser.eat(',');
      auto yDisp = parser.getSignedInt();
      std::ignore = parser.drop(6); // drop from
      auto fromName = parser.word();
      auto from =
          graph.getOrCreateWithValue(std::string{fromName}, std::nullopt);
      auto to = graph.getOrCreateWithValue(std::string{ID}, std::nullopt);
      recordName(std::string{fromName}, from);
      recordName(std::string{ID}, to);
      constraints.push_back(Displacement{from, to, {xDisp, yDisp}});
    };
    auto parseBetween = [this](std::string_view ID, utils::Parser &parser) {
      std::ignore = parser.drop(8); // drop between
      auto anchor0Name = parser.word();
      auto anchor0 =
          graph.getOrCreateWithValue(std::string{anchor0Name}, std::nullopt);
      std::ignore = parser.drop(5); // drop and
      auto anchor1Name = parser.word();
      auto anchor1 =
          graph.getOrCreateWithValue(std::string{anchor1Name}, std::nullopt);
      auto mid = graph.getOrCreateWithValue(std::string{ID}, std::nullopt);
      recordName(std::string{anchor0Name}, anchor0);
      recordName(std::string{anchor1Name}, anchor1);
      recordName(std::string{ID}, mid);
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

  void writeLpModel() {
    auto var = [this](size_t index, char axis) {
      return std::format("{}_{}", axis, nodeNames[index]);
    };

    std::println("min: 0;");
    for (auto const &[id, point] : anchors) {
      std::println("{} = {};", var(id.id(), 'x'), point.x());
      std::println("{} = {};", var(id.id(), 'y'), point.y());
    }
    for (auto const &constraint : constraints) {
      std::visit(
          utils::Visitor{
              [&](Displacement dis) {
                std::println("{} - {} = {};", var(dis.to.id(), 'x'),
                             var(dis.from.id(), 'x'), dis.displacement.dx());
                std::println("{} - {} = {};", var(dis.to.id(), 'y'),
                             var(dis.from.id(), 'y'), dis.displacement.dy());
              },
              [&](MidPoint mp) {
                std::println("2 {} - {} - {} = 0;", var(mp.middle.id(), 'x'),
                             var(mp.first.id(), 'x'), var(mp.second.id(), 'x'));
                std::println("2 {} - {} - {} = 0;", var(mp.middle.id(), 'y'),
                             var(mp.first.id(), 'y'), var(mp.second.id(), 'y'));
              }},
          constraint);
    }
  }
};
} // namespace

int main() {
  ShovelExplorer se{utils::getLines()};
  se.writeLpModel();
  return 0;
}
