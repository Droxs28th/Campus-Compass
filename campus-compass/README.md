# Campus Compass

Campus Compass finds the shortest walking route between buildings on the
University of Illinois Chicago campus, using real footpath data from
OpenStreetMap. It runs as a small C++ web server with an interactive map,
and also as a command-line tool.

It can also find a fair meeting spot: give it two buildings and it picks
the building nearest their midpoint, then shows each person's route there.

## How it works

1. **Load the map.** `data/uic_campus.json` lists campus buildings,
   footway waypoints and the footways that connect them. Each footway
   segment becomes a pair of directed edges, weighted by its length in miles.
2. **Connect buildings.** A building's center usually isn't on a footpath,
   so each building is linked to every waypoint within 0.036 miles (about
   58 m). Distances use the haversine formula.
3. **Route.** Dijkstra's algorithm with a binary heap finds the shortest
   path. Routes may start and end at buildings but never pass *through*
   one, so they follow real paths instead of cutting across buildings.
4. **Serve.** An HTTP server answers JSON requests, and a Leaflet map in
   the browser draws the results.

The full campus graph has 58 buildings, 7,715 vertices and 23,402 directed
edges. It loads in well under a second.

## Getting started

You need a C++17 compiler and `make`. To build and run the tests you also
need [GoogleTest](https://github.com/google/googletest).

On Ubuntu or WSL:

```bash
sudo apt install build-essential libgtest-dev
```

On macOS:

```bash
brew install googletest
```

Then build everything and start the web app:

```bash
make
./campus_server
```

Open <http://localhost:8080>. Run the binaries from the project root so they
can find `data/` and `www/`. Both take an optional map file argument, and
the server also takes an optional port:

```bash
./campus_server data/uic_campus.json 9000
```

For the command-line version:

```bash
./campus_cli
```

To build and run the tests:

```bash
make test
```

## Using the web app

- **Route:** enter a start and end building, by name, part of a name or
  abbreviation (for example `SRF` or `Library`), and press *Find route*.
- **Meet up:** enter two buildings and get a meeting point plus a route
  for each person.
- Click the map to fill the highlighted box with the nearest building.

## HTTP API

All endpoints are `GET` requests and return JSON. Building parameters
accept an ID, an abbreviation or part of a name.

| Endpoint | Description |
| --- | --- |
| `/api/buildings?q=TEXT&limit=N` | Buildings whose name contains `TEXT` (default limit 15) |
| `/api/nearest?lat=..&lon=..` | The building closest to a point |
| `/api/route?from=A&to=B` | `{from, to, miles, points: [[lat, lon], ...]}` |
| `/api/meet?a=A&b=B` | `{a, b, meet, routes: [route, route]}` |

Errors come back with a 4xx status and a body of `{"error": "..."}`.

## Project layout

```
src/
  graph.h        generic adjacency-list graph (header-only template)
  geo.h/.cpp     coordinates, haversine distance, geographic midpoint
  campus.h/.cpp  map loading, building lookup, Dijkstra's shortest path
  server.cpp     HTTP server and JSON API
  cli.cpp        command-line interface
www/             front end (HTML, CSS, JavaScript with Leaflet)
tests/           GoogleTest unit tests and small test fixtures
data/            UIC campus map extract
third_party/     vendored single-header libraries (see below)
```

## Map data format

```json
{
  "buildings": [{"id": 1, "lat": 41.87, "lon": -87.65, "name": "Hall A", "abbr": "HA"}],
  "waypoints": [{"id": 2, "lat": 41.87, "lon": -87.65}],
  "footways":  [[2, 3, 4]]
}
```

Each footway is a chain of waypoint IDs. Any segment that refers to an
unknown waypoint is skipped.

## Credits and licenses

- Map data © [OpenStreetMap](https://www.openstreetmap.org/copyright)
  contributors, available under the
  [Open Database License (ODbL)](https://opendatacommons.org/licenses/odbl/).
  `data/uic_campus.json` is derived from OpenStreetMap, so it falls under
  the ODbL.
- Map tiles are served by the OpenStreetMap Foundation. Their
  [tile usage policy](https://operations.osmfoundation.org/policies/tiles/)
  allows light use such as development and demos. For heavier use, switch
  to another tile provider in `www/app.js`.
- Third-party code is listed in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
