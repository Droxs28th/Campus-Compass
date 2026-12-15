#pragma once

#include <cstdint>
#include <istream>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "geo.h"
#include "graph.h"

// Vertex IDs are OpenStreetMap node/way IDs; edge weights are miles.
using NodeId = long long;
using CampusGraph = Graph<NodeId, double>;

// Sentinel ID used when a lookup finds no building.
constexpr NodeId kNoBuilding = -1;

struct Building {
  NodeId id = kNoBuilding;
  Coordinates location;
  std::string name;
  std::string abbr;  // short code such as "SCE"; "?" when the data has none

  bool found() const { return id != kNoBuilding; }
};

// Everything loaded from a campus map file.
struct CampusMap {
  CampusGraph graph;
  std::vector<Building> buildings;
  // Locations of footway waypoints (buildings are kept in `buildings`).
  std::unordered_map<NodeId, Coordinates> waypoints;
};

// Buildings are linked to every waypoint within this many miles
// (about 58 meters), since building centers do not sit on footways.
constexpr double kBuildingLinkRadiusMiles = 0.036;

// Reads a campus map in this JSON format:
//
//   {
//     "buildings": [{"id": 1, "lat": .., "lon": .., "name": "..", "abbr": ".."}],
//     "waypoints": [{"id": 2, "lat": .., "lon": ..}],
//     "footways":  [[2, 3, 4], ...]   // each is a chain of waypoint IDs
//   }
//
// Every footway segment becomes a pair of directed edges weighted by its
// length, and each building is linked both ways to nearby waypoints.
// Throws nlohmann::json::exception if the input is not valid JSON.
CampusMap loadCampusMap(std::istream &input);

// Finds a building whose abbreviation equals `query` exactly or whose name
// contains `query` (case-sensitive). An exact abbreviation match wins.
// Returns a Building with found() == false when nothing matches.
Building findBuilding(const std::vector<Building> &buildings,
                      const std::string &query);

// Returns every building whose name contains `query`, up to `limit` results.
std::vector<Building> searchBuildings(const std::vector<Building> &buildings,
                                      const std::string &query,
                                      std::size_t limit = SIZE_MAX);

// Returns the building closest to `point`, or a not-found Building if the
// list is empty.
Building closestBuilding(const std::vector<Building> &buildings,
                         Coordinates point);

// Dijkstra's algorithm. Returns the vertices on a shortest path from `start`
// to `target` (both included), or an empty vector if `target` is
// unreachable. Paths never pass *through* a vertex in `avoid`, but `start`
// and `target` themselves are allowed even if listed there; this is how
// routes are kept from cutting through buildings.
std::vector<NodeId> shortestPath(const CampusGraph &graph, NodeId start,
                                 NodeId target,
                                 const std::set<NodeId> &avoid = {});

// Total length of `path` in miles, or -1 if two consecutive vertices are
// not joined by an edge.
double pathLength(const CampusGraph &graph, const std::vector<NodeId> &path);
