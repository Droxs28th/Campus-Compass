#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "graph.h"

TEST(Graph, StartsEmpty) {
  Graph<int, double> g;
  EXPECT_EQ(g.numVertices(), 0u);
  EXPECT_EQ(g.numEdges(), 0u);
  EXPECT_TRUE(g.getVertices().empty());
  EXPECT_TRUE(g.neighbors(1).empty());
}

TEST(Graph, AddVertexRejectsDuplicates) {
  Graph<std::string, int> g;
  EXPECT_TRUE(g.addVertex("a"));
  EXPECT_TRUE(g.addVertex("b"));
  EXPECT_FALSE(g.addVertex("a"));
  EXPECT_EQ(g.numVertices(), 2u);
  EXPECT_TRUE(g.hasVertex("a"));
  EXPECT_FALSE(g.hasVertex("c"));
}

TEST(Graph, AddEdgeNeedsBothEndpoints) {
  Graph<int, int> g;
  g.addVertex(1);
  EXPECT_FALSE(g.addEdge(1, 2, 5));
  EXPECT_FALSE(g.addEdge(2, 1, 5));
  EXPECT_EQ(g.numEdges(), 0u);
}

TEST(Graph, EdgesAreDirected) {
  Graph<int, int> g;
  g.addVertex(1);
  g.addVertex(2);
  ASSERT_TRUE(g.addEdge(1, 2, 7));

  int w = -1;
  EXPECT_TRUE(g.getWeight(1, 2, w));
  EXPECT_EQ(w, 7);
  EXPECT_FALSE(g.getWeight(2, 1, w));
  EXPECT_EQ(w, 7) << "weight must be untouched on a miss";
  EXPECT_EQ(g.neighbors(1), std::set<int>({2}));
  EXPECT_TRUE(g.neighbors(2).empty());
}

TEST(Graph, ReAddingAnEdgeOverwritesWithoutCountingTwice) {
  Graph<int, int> g;
  g.addVertex(1);
  g.addVertex(2);
  g.addEdge(1, 2, 3);
  g.addEdge(1, 2, 9);
  int w = 0;
  g.getWeight(1, 2, w);
  EXPECT_EQ(w, 9);
  EXPECT_EQ(g.numEdges(), 1u);
}

TEST(Graph, SelfLoopsAreAllowed) {
  Graph<int, int> g;
  g.addVertex(1);
  EXPECT_TRUE(g.addEdge(1, 1, 0));
  EXPECT_EQ(g.neighbors(1), std::set<int>({1}));
}

TEST(Graph, CompleteGraphCounts) {
  const int n = 30;
  Graph<int, int> g;
  for (int i = 0; i < n; ++i) g.addVertex(i);
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      if (i != j) g.addEdge(i, j, i + j);

  EXPECT_EQ(g.numVertices(), static_cast<size_t>(n));
  EXPECT_EQ(g.numEdges(), static_cast<size_t>(n * (n - 1)));
  EXPECT_EQ(g.neighbors(0).size(), static_cast<size_t>(n - 1));

  auto vertices = g.getVertices();
  std::sort(vertices.begin(), vertices.end());
  for (int i = 0; i < n; ++i) EXPECT_EQ(vertices[i], i);
}
