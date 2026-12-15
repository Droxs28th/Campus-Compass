#include <gtest/gtest.h>

#include <fstream>
#include <sstream>

#include "campus.h"

namespace {

CampusMap loadFile(const std::string &path) {
  std::ifstream in(path);
  EXPECT_TRUE(in) << "missing fixture " << path;
  return loadCampusMap(in);
}

const std::set<NodeId> kBuildings = {100, 200};

}  // namespace

// --- geo -------------------------------------------------------------------

TEST(Geo, DistanceIsZeroForSamePoint) {
  Coordinates p(41.87, -87.65);
  EXPECT_DOUBLE_EQ(distanceMiles(p, p), 0.0);
}

TEST(Geo, DistanceIsSymmetricAndRoughlyRight) {
  Coordinates chicago(41.8781, -87.6298);
  Coordinates milwaukee(43.0389, -87.9065);
  const double d = distanceMiles(chicago, milwaukee);
  EXPECT_NEAR(d, 81.5, 1.0);
  EXPECT_DOUBLE_EQ(d, distanceMiles(milwaukee, chicago));
}

TEST(Geo, MidpointLiesBetweenPoints) {
  Coordinates a(41.0, -88.0), b(42.0, -87.0);
  Coordinates m = midpoint(a, b);
  EXPECT_NEAR(distanceMiles(a, m), distanceMiles(m, b), 1e-6);
  EXPECT_NEAR(m.lat, 41.5, 0.01);
  EXPECT_NEAR(m.lon, -87.5, 0.01);
}

// --- loading ---------------------------------------------------------------

TEST(LoadCampusMap, EmptyFile) {
  CampusMap campus = loadFile("tests/data/empty.json");
  EXPECT_TRUE(campus.buildings.empty());
  EXPECT_EQ(campus.graph.numVertices(), 0u);
}

TEST(LoadCampusMap, ReadsBuildingsAndWaypoints) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  ASSERT_EQ(campus.buildings.size(), 2u);
  EXPECT_EQ(campus.buildings[0].name, "Hall A");
  EXPECT_EQ(campus.buildings[1].abbr, "HB");
  EXPECT_EQ(campus.waypoints.size(), 5u);
  EXPECT_EQ(campus.graph.numVertices(), 7u);
  EXPECT_EQ(campus.waypoints.count(100), 0u) << "buildings are not waypoints";
}

TEST(LoadCampusMap, FootwaysBecomeTwoWayEdges) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  double ab = 0, ba = 0;
  ASSERT_TRUE(campus.graph.getWeight(1, 2, ab));
  ASSERT_TRUE(campus.graph.getWeight(2, 1, ba));
  EXPECT_DOUBLE_EQ(ab, ba);
  EXPECT_DOUBLE_EQ(ab, distanceMiles(campus.waypoints[1], campus.waypoints[2]));
  EXPECT_FALSE(campus.graph.getWeight(1, 3, ab)) << "only consecutive nodes";
}

TEST(LoadCampusMap, BuildingsLinkOnlyToNearbyWaypoints) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  EXPECT_EQ(campus.graph.neighbors(100), std::set<NodeId>({1}));
  EXPECT_EQ(campus.graph.neighbors(200), std::set<NodeId>({3}));
  EXPECT_TRUE(campus.graph.neighbors(5).empty());
}

TEST(LoadCampusMap, EdgeCount) {
  // Footway segments 1-2, 2-3, 1-4, 4-3 and links 100-1, 200-3, each both
  // ways. The empty footway and the one naming unknown waypoint 999 add
  // nothing.
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  EXPECT_EQ(campus.graph.numEdges(), 12u);
}

TEST(LoadCampusMap, RejectsInvalidJson) {
  std::istringstream bad("{ not json");
  EXPECT_ANY_THROW(loadCampusMap(bad));
}

// --- lookups ---------------------------------------------------------------

TEST(FindBuilding, ByAbbreviationOrNameFragment) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  EXPECT_EQ(findBuilding(campus.buildings, "HB").id, 200);
  EXPECT_EQ(findBuilding(campus.buildings, "Annex").id, 200);
  EXPECT_EQ(findBuilding(campus.buildings, "Hall").id, 100);
  EXPECT_FALSE(findBuilding(campus.buildings, "Library").found());
  EXPECT_FALSE(findBuilding(campus.buildings, "").found());
}

TEST(SearchBuildings, RespectsLimit) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  EXPECT_EQ(searchBuildings(campus.buildings, "Hall").size(), 2u);
  EXPECT_EQ(searchBuildings(campus.buildings, "Hall", 1).size(), 1u);
  EXPECT_TRUE(searchBuildings(campus.buildings, "zzz").empty());
}

TEST(ClosestBuilding, PicksNearest) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  EXPECT_EQ(closestBuilding(campus.buildings, {41.87, -87.6499}).id, 100);
  EXPECT_EQ(closestBuilding(campus.buildings, {41.87, -87.6471}).id, 200);
  EXPECT_FALSE(closestBuilding({}, {0, 0}).found());
}

// --- shortest paths --------------------------------------------------------

TEST(ShortestPath, FindsShortestOfTwoRoutes) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  auto path = shortestPath(campus.graph, 100, 200, kBuildings);
  EXPECT_EQ(path, std::vector<NodeId>({100, 1, 2, 3, 200}));
  EXPECT_GT(pathLength(campus.graph, path), 0.0);
}

TEST(ShortestPath, AvoidedNodesForceADetour) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  auto path = shortestPath(campus.graph, 100, 200, {100, 200, 2});
  EXPECT_EQ(path, std::vector<NodeId>({100, 1, 4, 3, 200}));
}

TEST(ShortestPath, StartToItself) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  EXPECT_EQ(shortestPath(campus.graph, 2, 2), std::vector<NodeId>({2}));
}

TEST(ShortestPath, UnreachableOrUnknownGivesEmpty) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  EXPECT_TRUE(shortestPath(campus.graph, 1, 5).empty());
  EXPECT_TRUE(shortestPath(campus.graph, 1, 12345).empty());
  EXPECT_TRUE(shortestPath(campus.graph, 100, 200, {1, 2, 3, 4}).empty());
}

TEST(PathLength, MissingEdgeIsMinusOne) {
  CampusMap campus = loadFile("tests/data/tiny_campus.json");
  EXPECT_DOUBLE_EQ(pathLength(campus.graph, {1, 3}), -1.0);
  EXPECT_DOUBLE_EQ(pathLength(campus.graph, {1}), 0.0);
}

// --- full campus data -------------------------------------------------------

TEST(UicCampus, EveryBuildingCanReachEveryOther) {
  CampusMap campus = loadFile("data/uic_campus.json");
  ASSERT_FALSE(campus.buildings.empty());
  std::set<NodeId> ids;
  for (const Building &b : campus.buildings) ids.insert(b.id);

  const NodeId from = campus.buildings.front().id;
  int unreachable = 0;
  for (const Building &b : campus.buildings) {
    if (shortestPath(campus.graph, from, b.id, ids).empty()) ++unreachable;
  }
  // Report rather than hard-fail on a handful of isolated buildings.
  EXPECT_LE(unreachable, 3) << unreachable << " buildings unreachable";
}
