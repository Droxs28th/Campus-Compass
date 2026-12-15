#pragma once

#include <cstddef>
#include <set>
#include <unordered_map>
#include <vector>

// A directed, weighted graph stored as an adjacency list.
//
// Each vertex maps to a hash map of its outgoing edges (neighbor -> weight),
// so adding vertices, adding edges and looking up a weight are all O(1) on
// average.
//
// VertexT must be hashable and ordered (it is returned in a std::set).
template <typename VertexT, typename WeightT>
class Graph {
 public:
  // Adds `v`. Returns false if it was already in the graph.
  bool addVertex(const VertexT &v) {
    return adjacency_.try_emplace(v).second;
  }

  // Adds the edge from -> to, or replaces its weight if it already exists.
  // Returns false (and changes nothing) if either endpoint is missing.
  bool addEdge(const VertexT &from, const VertexT &to, const WeightT &weight) {
    auto fromIt = adjacency_.find(from);
    if (fromIt == adjacency_.end() || adjacency_.count(to) == 0) {
      return false;
    }
    auto [edgeIt, inserted] = fromIt->second.insert_or_assign(to, weight);
    (void)edgeIt;
    if (inserted) {
      ++edgeCount_;
    }
    return true;
  }

  // Looks up the weight of from -> to. Returns false if there is no such
  // edge, in which case `weight` is left untouched.
  bool getWeight(const VertexT &from, const VertexT &to, WeightT &weight) const {
    auto fromIt = adjacency_.find(from);
    if (fromIt == adjacency_.end()) {
      return false;
    }
    auto edgeIt = fromIt->second.find(to);
    if (edgeIt == fromIt->second.end()) {
      return false;
    }
    weight = edgeIt->second;
    return true;
  }

  // Vertices that `v` has an outgoing edge to (empty if `v` is unknown).
  std::set<VertexT> neighbors(const VertexT &v) const {
    std::set<VertexT> result;
    auto it = adjacency_.find(v);
    if (it != adjacency_.end()) {
      for (const auto &[neighbor, weight] : it->second) {
        (void)weight;
        result.insert(neighbor);
      }
    }
    return result;
  }

  // All vertices, in no particular order.
  std::vector<VertexT> getVertices() const {
    std::vector<VertexT> vertices;
    vertices.reserve(adjacency_.size());
    for (const auto &[vertex, edges] : adjacency_) {
      (void)edges;
      vertices.push_back(vertex);
    }
    return vertices;
  }

  bool hasVertex(const VertexT &v) const { return adjacency_.count(v) != 0; }

  std::size_t numVertices() const { return adjacency_.size(); }

  // Number of directed edges (an undirected link counts twice).
  std::size_t numEdges() const { return edgeCount_; }

 private:
  std::unordered_map<VertexT, std::unordered_map<VertexT, WeightT>> adjacency_;
  std::size_t edgeCount_ = 0;
};
