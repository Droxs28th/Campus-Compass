#include "campus.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <unordered_set>
#include <utility>

#include "json.hpp"

using json = nlohmann::json;

CampusMap loadCampusMap(std::istream &input) {
  CampusMap map;
  json data = json::parse(input);

  for (const auto &b : data.value("buildings", json::array())) {
    Building building;
    building.id = b.at("id").get<NodeId>();
    building.location = Coordinates(b.value("lat", 0.0), b.value("lon", 0.0));
    building.name = b.value("name", "");
    building.abbr = b.value("abbr", "");
    map.buildings.push_back(building);
    map.graph.addVertex(building.id);
  }

  for (const auto &w : data.value("waypoints", json::array())) {
    const NodeId id = w.at("id").get<NodeId>();
    map.waypoints[id] = Coordinates(w.value("lat", 0.0), w.value("lon", 0.0));
    map.graph.addVertex(id);
  }

  // Each footway is a chain of waypoints; link consecutive pairs both ways.
  for (const auto &footway : data.value("footways", json::array())) {
    for (std::size_t i = 1; i < footway.size(); ++i) {
      const NodeId a = footway[i - 1].get<NodeId>();
      const NodeId b = footway[i].get<NodeId>();
      auto aIt = map.waypoints.find(a);
      auto bIt = map.waypoints.find(b);
      if (aIt == map.waypoints.end() || bIt == map.waypoints.end()) {
        continue;  // skip segments that reference unknown waypoints
      }
      const double miles = distanceMiles(aIt->second, bIt->second);
      map.graph.addEdge(a, b, miles);
      map.graph.addEdge(b, a, miles);
    }
  }

  // Building centers are not on any footway, so connect each building to
  // the waypoints around it.
  for (const Building &building : map.buildings) {
    for (const auto &[waypointId, location] : map.waypoints) {
      const double miles = distanceMiles(building.location, location);
      if (miles <= kBuildingLinkRadiusMiles) {
        map.graph.addEdge(building.id, waypointId, miles);
        map.graph.addEdge(waypointId, building.id, miles);
      }
    }
  }

  return map;
}

Building findBuilding(const std::vector<Building> &buildings,
                      const std::string &query) {
  if (query.empty()) {
    return Building{};
  }
  for (const Building &b : buildings) {
    if (b.abbr == query) {
      return b;
    }
  }
  for (const Building &b : buildings) {
    if (b.name.find(query) != std::string::npos) {
      return b;
    }
  }
  return Building{};
}

std::vector<Building> searchBuildings(const std::vector<Building> &buildings,
                                      const std::string &query,
                                      std::size_t limit) {
  std::vector<Building> matches;
  for (const Building &b : buildings) {
    if (matches.size() >= limit) {
      break;
    }
    if (b.name.find(query) != std::string::npos) {
      matches.push_back(b);
    }
  }
  return matches;
}

Building closestBuilding(const std::vector<Building> &buildings,
                         Coordinates point) {
  Building best;
  double bestMiles = std::numeric_limits<double>::infinity();
  for (const Building &b : buildings) {
    const double miles = distanceMiles(b.location, point);
    if (miles < bestMiles) {
      bestMiles = miles;
      best = b;
    }
  }
  return best;
}

std::vector<NodeId> shortestPath(const CampusGraph &graph, NodeId start,
                                 NodeId target, const std::set<NodeId> &avoid) {
  if (!graph.hasVertex(start) || !graph.hasVertex(target)) {
    return {};
  }
  if (start == target) {
    return {start};
  }

  std::unordered_map<NodeId, double> best;  // shortest known distance
  std::unordered_map<NodeId, NodeId> previous;
  std::unordered_set<NodeId> settled;

  // Min-heap of (distance, vertex).
  using Entry = std::pair<double, NodeId>;
  std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> frontier;

  best[start] = 0.0;
  frontier.push({0.0, start});

  while (!frontier.empty()) {
    const auto [distance, current] = frontier.top();
    frontier.pop();

    // A vertex can be queued several times; only the first pop counts.
    if (!settled.insert(current).second) {
      continue;
    }
    if (current == target) {
      break;
    }

    for (NodeId next : graph.neighbors(current)) {
      if (next != target && avoid.count(next)) {
        continue;
      }
      double weight = 0.0;
      graph.getWeight(current, next, weight);

      const double candidate = distance + weight;
      auto it = best.find(next);
      if (it == best.end() || candidate < it->second) {
        best[next] = candidate;
        previous[next] = current;
        frontier.push({candidate, next});
      }
    }
  }

  if (!settled.count(target)) {
    return {};
  }

  // Walk back from the target, then flip into start -> target order.
  std::vector<NodeId> path{target};
  for (NodeId v = target; v != start;) {
    v = previous.at(v);
    path.push_back(v);
  }
  std::reverse(path.begin(), path.end());
  return path;
}

double pathLength(const CampusGraph &graph, const std::vector<NodeId> &path) {
  double total = 0.0;
  for (std::size_t i = 1; i < path.size(); ++i) {
    double weight = 0.0;
    if (!graph.getWeight(path[i - 1], path[i], weight)) {
      return -1.0;
    }
    total += weight;
  }
  return total;
}
