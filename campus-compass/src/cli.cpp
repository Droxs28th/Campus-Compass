// Command-line version of Campus Compass.
//
// Asks for two buildings, picks the building nearest the midpoint between
// them as a meeting spot, and prints each person's walking route there.
//
// Usage: campus_cli [map.json]

#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "campus.h"

namespace {

void printBuilding(const std::string &label, const Building &b) {
  std::cout << label << ": " << b.name << " [" << b.abbr << "] (" << b.location.lat
            << ", " << b.location.lon << ")\n";
}

void printRoute(const std::string &who, const CampusGraph &graph,
                const std::vector<NodeId> &path) {
  std::cout << who << " walks " << pathLength(graph, path) << " miles via "
            << path.size() << " points:\n  ";
  for (std::size_t i = 0; i < path.size(); ++i) {
    std::cout << (i ? " -> " : "") << path[i];
  }
  std::cout << "\n";
}

// Prompts until the user names a building or enters "#". Returns false on "#"
// or end of input.
bool askForBuilding(const std::string &prompt, const std::vector<Building> &buildings,
                    Building &out) {
  std::string query;
  while (true) {
    std::cout << prompt << " (name or abbreviation, # to quit)> ";
    if (!std::getline(std::cin, query) || query == "#") {
      return false;
    }
    out = findBuilding(buildings, query);
    if (out.found()) {
      return true;
    }
    std::cout << "No building matches \"" << query << "\".\n";
  }
}

}  // namespace

int main(int argc, char **argv) {
  const std::string mapPath = argc > 1 ? argv[1] : "data/uic_campus.json";
  std::ifstream input(mapPath);
  if (!input) {
    std::cerr << "Could not open " << mapPath << "\n";
    return 1;
  }

  const CampusMap campus = loadCampusMap(input);
  std::cout << std::setprecision(6) << "Loaded " << campus.buildings.size()
            << " buildings, " << campus.graph.numVertices() << " vertices, "
            << campus.graph.numEdges() << " edges.\n";

  std::set<NodeId> buildingIds;
  for (const Building &b : campus.buildings) {
    buildingIds.insert(b.id);
  }

  Building first, second;
  while (askForBuilding("\nPerson 1's building", campus.buildings, first) &&
         askForBuilding("Person 2's building", campus.buildings, second)) {
    const Building meet =
        closestBuilding(campus.buildings, midpoint(first.location, second.location));

    std::cout << "\n";
    printBuilding("Person 1", first);
    printBuilding("Person 2", second);
    printBuilding("Meet at", meet);

    const auto route1 = shortestPath(campus.graph, first.id, meet.id, buildingIds);
    const auto route2 = shortestPath(campus.graph, second.id, meet.id, buildingIds);
    if (route1.empty() || route2.empty()) {
      std::cout << "No walking route found for at least one person.\n";
      continue;
    }
    printRoute("Person 1", campus.graph, route1);
    printRoute("Person 2", campus.graph, route2);
  }

  std::cout << "Goodbye.\n";
  return 0;
}
