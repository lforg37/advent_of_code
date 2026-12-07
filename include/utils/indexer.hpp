#ifndef UTILS_INDEXER_HPP
#define UTILS_INDEXER_HPP
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <sys/types.h>
#include <unordered_map>
#include <vector>
namespace utils {
template <typename KeyType, typename NodeType> class GraphIndexer;
namespace detail {
class IndexPasskey {
private:
  explicit constexpr IndexPasskey() = default;
  template <typename K, typename N> friend class ::utils::GraphIndexer;
};
} // namespace detail

class InternalID {
public:
  constexpr explicit InternalID(size_t id, detail::IndexPasskey) : _id{id} {}
  constexpr size_t id() const { return _id; }
  constexpr bool operator==(InternalID const &) const = default;

private:
  size_t _id;
};

enum struct VisitState : std::uint8_t { UNVISITED, VISITING, VISITED };
class ExplorationIndex {
public:
  class VisitRAII {
  private:
    VisitRAII(InternalID id, ExplorationIndex &index) : _id{id}, _index{index} {
      _index._visitState[id.id()] = VisitState::VISITING;
    }

  public:
    VisitRAII(VisitRAII const &) = delete;
    VisitRAII(VisitRAII &&other) : _id{std::nullopt}, _index{other._index} {
      std::swap(_id, other._id);
    };
    VisitRAII &operator=(VisitRAII &&) = delete;
    VisitRAII &operator=(VisitRAII const &) = delete;
    ~VisitRAII() {
      if (_id) {
        _index.markVisited(*_id);
      }
    }
    InternalID id() { return *_id; }

  private:
    std::optional<InternalID> _id;
    ExplorationIndex &_index;
    friend ExplorationIndex;
  };

  constexpr explicit ExplorationIndex(size_t size, detail::IndexPasskey) {
    _visitState.resize(size, VisitState::UNVISITED);
  }

  VisitRAII visit(InternalID id) { return VisitRAII{id, *this}; }
  VisitState getStateFor(InternalID id) { return _visitState[id.id()]; }

private:
  void markVisited(InternalID id) {
    _visitState[id.id()] = VisitState::VISITED;
  }
  std::vector<VisitState> _visitState;
  friend VisitRAII;
};

// TODO: see how to support transparent lookup
template <typename KeyType, typename NodeType> class GraphIndexer {
private:
  using key_t = KeyType;
  using node_t = NodeType;

public:
  InternalID createOrUpdateNode(KeyType const &key, NodeType &&node) {
    auto iter = index.find(key);
    if (iter == index.end()) {
      size_t idVal = nodes.size();
      auto id = InternalID{idVal, detail::IndexPasskey{}};
      index.emplace(key, id);
      nodes.push_back(std::move(node));
      return id;
    }
    nodes[iter->second.id()] = std::move(node);
    return iter->second;
  }

  InternalID getOrCreateWithValue(KeyType const &key, NodeType &&defaultVal) {
    {
      auto existingNode = getIdFor(key);
      if (existingNode)
        return existingNode.value();
    }
    return createOrUpdateNode(key, std::move(defaultVal));
  }

  node_t &getNodeFor(InternalID id) { return nodes[id.id()]; }

  std::optional<InternalID> getIdFor(KeyType const &key) {
    auto iter = index.find(key);
    if (iter == index.end())
      return std::nullopt;
    return iter->second;
  }

  ExplorationIndex getExplorationIndex() const {
    return ExplorationIndex{nodes.size(), detail::IndexPasskey{}};
  }

  constexpr size_t size() const { return nodes.size(); }

  std::span<node_t> getNodes() { return nodes; }

private:
  std::vector<node_t> nodes;
  std::unordered_map<key_t, InternalID> index;
};
} // namespace utils
#endif // UTILS_INDEXER_HPP
