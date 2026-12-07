#include "utils/io.hpp"
#include "utils/parser.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <iterator>
#include <limits>
#include <optional>
#include <print>
#include <ranges>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

namespace {
template <class... Ts> struct overloaded : Ts... {
  using Ts::operator()...;
};

class Grid {
public:
  template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>,
                                 std::string_view>
  constexpr Grid(R lines) : exterior(0) {
    connectivityList.emplace_back(std::nullopt);
    for (auto line : lines) {
      utils::Parser parser{line};
      auto source = nodeForPublicId(NodePublicId{parser.getUnsignedInt()});
      parser.eat('-');
      while (!parser.empty()) {
        auto dest = nodeForPublicId(NodePublicId{parser.getUnsignedInt()});
        parser.eat(',');
        connect(source, dest);
      }
    }
    // Connecting node to exterior node
    for (auto const &[id, node] :
         connectivityList | std::views::enumerate | std::views::drop(1)) {
      if (node.neighborsId.size() < 4) {
        connect(exterior, NodeInternalId{static_cast<size_t>(id)});
      }
    }
  }

  size_t gridCenterId() const {
    auto distToExterior = distToNode(exterior);
    auto largestDist =
        std::max_element(begin(distToExterior), end(distToExterior));
    auto largestId = std::distance(begin(distToExterior), largestDist);
    return connectivityList[largestId].id->id;
  }

private:
  struct NodeInternalId {
    explicit NodeInternalId(size_t id) : id(id) {};
    NodeInternalId(NodeInternalId const &) = default;
    NodeInternalId(NodeInternalId &&) = default;
    size_t id;
  };

  struct NodePublicId {
    explicit NodePublicId(size_t id) : id(id) {};
    NodePublicId(NodePublicId const &) = default;
    NodePublicId(NodePublicId &&) = default;
    bool operator==(const NodePublicId &) const = default;
    size_t id;
  };

  struct PublicNodeIdHash {
    constexpr size_t operator()(NodePublicId const &v) const {
      return std::hash<size_t>{}(v.id);
    }
  };

  struct Node {
    std::optional<NodePublicId> id;
    std::vector<size_t> neighborsId;
  };

  std::vector<size_t> distToNode(NodeInternalId source) const {
    std::vector<size_t> distances;
    distances.resize(connectivityList.size(), 0);
    std::deque<size_t> explorationQueue;
    explorationQueue.push_back(source.id);
    while (!explorationQueue.empty()) {
      auto topId = explorationQueue.front();
      explorationQueue.pop_front();
      Node const &curNode = connectivityList[topId];
      size_t curDist = distances[topId];
      for (auto candId : curNode.neighborsId) {
        if (candId != source.id && distances[candId] == 0) {
          distances[candId] = curDist + 1;
          explorationQueue.push_back(candId);
        }
      }
    }
    return distances;
  }

  constexpr NodeInternalId nodeForPublicId(NodePublicId publicId) {
    auto res = publicToInternalID.find(publicId);
    if (res == publicToInternalID.end()) {
      auto internalId = NodeInternalId{connectivityList.size()};
      connectivityList.emplace_back(publicId);
      publicToInternalID.emplace(publicId, internalId);
      return internalId;
    }
    return res->second;
  }

  constexpr void connect(NodeInternalId src, NodeInternalId dst) {
    connectivityList[src.id].neighborsId.push_back(dst.id);
    connectivityList[dst.id].neighborsId.push_back(src.id);
  }

  std::vector<Node> connectivityList;
  std::unordered_map<NodePublicId, NodeInternalId, PublicNodeIdHash>
      publicToInternalID;
  NodeInternalId exterior;
};
} // namespace

int main() {
  Grid g{utils::getLines()};
  std::println("ID of center: {}", g.gridCenterId());
  return 0;
}
