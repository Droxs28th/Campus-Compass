#pragma once

// Geographic helpers: a latitude/longitude pair, great-circle distance and
// the midpoint between two points.

struct Coordinates {
  double lat = 0.0;  // degrees, positive north of the equator
  double lon = 0.0;  // degrees, positive east of Greenwich

  Coordinates() = default;
  Coordinates(double lat, double lon) : lat(lat), lon(lon) {}

  bool operator==(const Coordinates &other) const {
    return lat == other.lat && lon == other.lon;
  }
};

// Great-circle distance between two points in miles (haversine formula).
// Symmetric: distanceMiles(a, b) == distanceMiles(b, a).
double distanceMiles(Coordinates a, Coordinates b);

// Geographic midpoint of the great-circle arc between two points.
Coordinates midpoint(Coordinates a, Coordinates b);
