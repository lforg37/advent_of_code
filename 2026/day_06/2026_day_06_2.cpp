#include "utils/io.hpp"
#include "utils/parser.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <deque>
#include <functional>
#include <optional>
#include <print>
#include <ranges>
#include <span>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace {
template <class... Ts> struct overloaded : Ts... {
  using Ts::operator()...;
};

class Point {
public:
  constexpr Point(int x, int y) : _x{x}, _y(y) {}
  constexpr int x() const { return _x; }
  constexpr int y() const { return _y; }
  bool operator==(const Point &) const = default;

private:
  int _x;
  int _y;
};

// Segment of a line, endpoints ordered leftmost/rightmost
// (careful if reusing, does not handle vertical lines)
class Segment {
public:
  constexpr Segment(Point a, Point b) : Segment{ordered(a, b)} {}
  constexpr Point left() const { return _left; }
  constexpr Point right() const { return _right; }
  bool operator==(const Segment &) const = default;
  // Direction coefficient of the carrying line
  constexpr int slope() const {
    return (right().y() - left().y()) / (right().x() - left().x());
  }
  // Y-intercept of the carrying line
  constexpr int intercept() const { return left().y() - slope() * left().x(); }

private:
  constexpr Segment(std::pair<Point, Point> endpoints)
      : _left{endpoints.first}, _right{endpoints.second} {}
  // Endpoints ordered by x, then by y (verticals: lowest y leftmost)
  static constexpr std::pair<Point, Point> ordered(Point a, Point b) {
    if (b.x() < a.x() || (b.x() == a.x() && b.y() < a.y()))
      return {b, a};
    return {a, b};
  }

  Point _left;
  Point _right;
};

struct Nil {
  bool operator==(const Nil &) const = default;
};

using GridIntersect = std::variant<Nil, Segment, Point>;

constexpr GridIntersect intersect(Nil, auto) { return Nil{}; }

constexpr GridIntersect intersect(Segment s0, Segment s1) {
  int m0 = s0.slope();
  int m1 = s1.slope();
  int b0 = s0.intercept();
  int b1 = s1.intercept();
  if (m0 == m1) {
    // Same slope: overlap on the shared line, if any
    if (b0 != b1)
      return Nil{};
    int left = std::max(s0.left().x(), s1.left().x());
    int right = std::min(s0.right().x(), s1.right().x());
    if (left > right)
      return Nil{};
    if (left == right)
      return Point{left, b0 + m0 * left};
    return Segment{Point{left, b0 + m0 * left}, Point{right, b0 + m0 * right}};
  }
  // Differing slopes: unique crossing, on the grid only if it divides
  // evenly, and on both segments only within their x ranges
  if ((b1 - b0) % (m0 - m1) != 0)
    return Nil{};
  int x = (b1 - b0) / (m0 - m1);
  int y = b0 + m0 * x;
  if (x < s0.left().x() || x > s0.right().x() || x < s1.left().x() ||
      x > s1.right().x())
    return Nil{};
  return Point{x, y};
}

constexpr GridIntersect intersect(Segment s, Point p) {
  if (p.x() < s.left().x() || p.x() > s.right().x() ||
      p.y() != s.slope() * p.x() + s.intercept())
    return Nil{};
  return p;
}

constexpr GridIntersect intersect(Point a, Point b) {
  return a == b ? GridIntersect{a} : GridIntersect{Nil{}};
}

// Swap the pair into increasing alternative index order, then dispatch to
// the overloads above
constexpr GridIntersect intersect(GridIntersect a, GridIntersect b) {
  if (a.index() > b.index())
    std::swap(a, b);
  return std::visit([](auto x, auto y) { return intersect(x, y); }, a, b);
}

// The four envelope segments of the L1 sphere of radius distance around p
constexpr std::array<Segment, 4> generateConstraintSegments(Point p,
                                                            size_t distance) {
  auto d = static_cast<int>(distance);
  Point right{p.x() + d, p.y()};
  Point top{p.x(), p.y() - d};
  Point left{p.x() - d, p.y()};
  Point bottom{p.x(), p.y() + d};
  return {Segment{top, right}, Segment{right, bottom}, Segment{bottom, left},
          Segment{left, top}};
}

// All pairwise intersections of two spans of GridIntersect-convertibles,
// keeping every distinct non-Nil result
template <class T, class U>
  requires std::convertible_to<T, GridIntersect> &&
           std::convertible_to<U, GridIntersect>
std::vector<GridIntersect> intersectAll(std::span<T const> a,
                                        std::span<U const> b) {
  std::vector<GridIntersect> out{};
  for (T const &first : a)
    for (U const &second : b) {
      auto res = intersect(GridIntersect{first}, GridIntersect{second});
      if (!std::holds_alternative<Nil>(res) &&
          std::ranges::find(out, res) == out.end())
        out.push_back(res);
    }
  return out;
}

// True when the intersection pins a single known position
bool isSinglePoint(std::span<GridIntersect const> candidates) {
  return candidates.size() == 1 &&
         std::holds_alternative<Point>(candidates.front());
}

class Grid {
public:
  template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>,
                                 std::string_view>
  constexpr Grid(R lines) {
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
  }

  Point get2026Coordinates() const {
    auto getNodeFromPublicId = [this](size_t i) {
      auto res = publicToInternalID.find(NodePublicId{i});
      assert(res != publicToInternalID.end());
      return res->second;
    };
    auto id2026 = getNodeFromPublicId(2026);
    std::vector<size_t> const distTo2026 = distToNode(id2026);
    // The three nodes with known coordinates
    std::array<Point, 3> const anchorPos{Point{47, 30}, Point{29, 59},
                                         Point{56, 35}};
    std::array<NodeInternalId, 3> const anchorIds{
        getNodeFromPublicId(1), getNodeFromPublicId(2), getNodeFromPublicId(3)};
    std::array<std::vector<size_t>, 3> distToAnchor{};
    for (size_t k = 0; k < 3; ++k)
      distToAnchor[k] = distToNode(anchorIds[k]);

    // All positions at exact L1 distance of the anchors
    auto positionsFor = [&](size_t id) {
      auto byTwoAnchors = intersectAll(
          std::span<Segment const>{
              generateConstraintSegments(anchorPos[0], distToAnchor[0][id])},
          std::span<Segment const>{
              generateConstraintSegments(anchorPos[1], distToAnchor[1][id])});
      return intersectAll(std::span<GridIntersect const>{byTwoAnchors},
                          std::span<Segment const>{generateConstraintSegments(
                              anchorPos[2], distToAnchor[2][id])});
    };

    auto candidates = positionsFor(id2026.id);
    for (size_t id = 0;
         id < connectivityList.size() && !isSinglePoint(candidates); ++id) {
      if (id == id2026.id ||
          std::ranges::any_of(anchorIds,
                              [id](NodeInternalId a) { return a.id == id; }))
        continue;
      auto landmarkCandidates = positionsFor(id);
      if (!isSinglePoint(landmarkCandidates))
        continue;
      auto landmark = std::get<Point>(landmarkCandidates.front());
      candidates =
          intersectAll(std::span<GridIntersect const>{candidates},
                       std::span<Segment const>{generateConstraintSegments(
                           landmark, distTo2026[id])});
    }
    return std::get<Point>(candidates.front());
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
};
} // namespace

int main() {
  Grid g{utils::getLines()};
  auto coordinates = g.get2026Coordinates();
  std::println("Coordinates of 2026: ({}, {})", coordinates.x(),
               coordinates.y());
  return 0;
}
