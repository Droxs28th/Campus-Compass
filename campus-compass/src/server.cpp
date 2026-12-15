// HTTP server for Campus Compass: serves the map page in www/ and a small
// JSON API.
//
// Usage: campus_server [map.json] [port]
//
// Endpoints (all GET, all return JSON):
//   /api/buildings?q=TEXT&limit=N  buildings whose name contains TEXT
//   /api/nearest?lat=..&lon=..     building closest to a point
//   /api/route?from=A&to=B         walking route between two buildings
//   /api/meet?a=A&b=B              meeting building near the midpoint of A and
//                                  B, plus each person's route to it
//
// A, B, from and to may be a building ID, an abbreviation or part of a name.

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>

#include "campus.h"
#include "httplib.h"
#include "json.hpp"

using json = nlohmann::json;

namespace {

json toJson(const Building &b) {
  return {{"id", b.id}, {"name", b.name}, {"abbr", b.abbr},
          {"lat", b.location.lat}, {"lon", b.location.lon}};
}

// Accepts a numeric building ID first, then falls back to a name search.
Building resolveBuilding(const CampusMap &campus, const std::string &query) {
  if (!query.empty() && query.find_first_not_of("0123456789") == std::string::npos) {
    try {
      const NodeId id = std::stoll(query);
      for (const Building &b : campus.buildings) {
        if (b.id == id) {
          return b;
        }
      }
    } catch (const std::out_of_range &) {
      // Too long to be an ID; treat it as a name.
    }
  }
  return findBuilding(campus.buildings, query);
}

json routeJson(const CampusMap &campus, const std::vector<NodeId> &path) {
  json points = json::array();
  for (NodeId id : path) {
    auto wp = campus.waypoints.find(id);
    if (wp != campus.waypoints.end()) {
      points.push_back({wp->second.lat, wp->second.lon});
      continue;
    }
    for (const Building &b : campus.buildings) {
      if (b.id == id) {
        points.push_back({b.location.lat, b.location.lon});
        break;
      }
    }
  }
  return {{"miles", pathLength(campus.graph, path)}, {"points", points}};
}

void sendJson(httplib::Response &res, const json &body, int status = 200) {
  res.status = status;
  res.set_content(body.dump(), "application/json");
}

void sendError(httplib::Response &res, int status, const std::string &message) {
  sendJson(res, {{"error", message}}, status);
}

}  // namespace

int main(int argc, char **argv) {
  const std::string mapPath = argc > 1 ? argv[1] : "data/uic_campus.json";
  const int port = argc > 2 ? std::stoi(argv[2]) : 8080;

  const auto started = std::chrono::steady_clock::now();
  std::ifstream input(mapPath);
  if (!input) {
    std::cerr << "Could not open " << mapPath << "\n";
    return 1;
  }
  const CampusMap campus = loadCampusMap(input);
  const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::steady_clock::now() - started);
  std::cout << "Loaded " << campus.buildings.size() << " buildings and "
            << campus.graph.numEdges() << " edges in " << elapsed.count()
            << " ms.\n";

  // Routes may start and end at buildings but never cut through one.
  std::set<NodeId> buildingIds;
  for (const Building &b : campus.buildings) {
    buildingIds.insert(b.id);
  }

  httplib::Server server;
  server.set_mount_point("/", "./www");

  server.Get("/api/buildings", [&](const httplib::Request &req, httplib::Response &res) {
    const std::string query = req.get_param_value("q");
    std::size_t limit = 15;
    if (req.has_param("limit")) {
      limit = std::stoul(req.get_param_value("limit"));
    }
    json list = json::array();
    for (const Building &b : searchBuildings(campus.buildings, query, limit)) {
      list.push_back(toJson(b));
    }
    sendJson(res, list);
  });

  server.Get("/api/nearest", [&](const httplib::Request &req, httplib::Response &res) {
    if (!req.has_param("lat") || !req.has_param("lon")) {
      return sendError(res, 400, "lat and lon are required");
    }
    const Coordinates point(std::stod(req.get_param_value("lat")),
                            std::stod(req.get_param_value("lon")));
    const Building b = closestBuilding(campus.buildings, point);
    if (!b.found()) {
      return sendError(res, 404, "no buildings loaded");
    }
    sendJson(res, toJson(b));
  });

  server.Get("/api/route", [&](const httplib::Request &req, httplib::Response &res) {
    const Building from = resolveBuilding(campus, req.get_param_value("from"));
    const Building to = resolveBuilding(campus, req.get_param_value("to"));
    if (!from.found() || !to.found()) {
      return sendError(res, 404, "building not found");
    }
    const auto path = shortestPath(campus.graph, from.id, to.id, buildingIds);
    if (path.empty()) {
      return sendError(res, 404, "no walking route between those buildings");
    }
    json body = routeJson(campus, path);
    body["from"] = toJson(from);
    body["to"] = toJson(to);
    sendJson(res, body);
  });

  server.Get("/api/meet", [&](const httplib::Request &req, httplib::Response &res) {
    const Building a = resolveBuilding(campus, req.get_param_value("a"));
    const Building b = resolveBuilding(campus, req.get_param_value("b"));
    if (!a.found() || !b.found()) {
      return sendError(res, 404, "building not found");
    }
    const Building meet =
        closestBuilding(campus.buildings, midpoint(a.location, b.location));
    const auto pathA = shortestPath(campus.graph, a.id, meet.id, buildingIds);
    const auto pathB = shortestPath(campus.graph, b.id, meet.id, buildingIds);
    if (pathA.empty() || pathB.empty()) {
      return sendError(res, 404, "no walking route to the meeting point");
    }
    sendJson(res, {{"a", toJson(a)},
                   {"b", toJson(b)},
                   {"meet", toJson(meet)},
                   {"routes", {routeJson(campus, pathA), routeJson(campus, pathB)}}});
  });

  // Bad numeric parameters (stod/stoul) end up here.
  server.set_exception_handler(
      [](const httplib::Request &, httplib::Response &res, std::exception_ptr) {
        sendError(res, 400, "invalid request");
      });

  std::cout << "Open http://localhost:" << port << " in your browser. "
            << "Press Ctrl-C to stop.\n";
  if (!server.listen("localhost", port)) {
    std::cerr << "Could not listen on port " << port << "\n";
    return 1;
  }
  return 0;
}
