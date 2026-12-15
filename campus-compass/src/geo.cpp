#include "geo.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kEarthRadiusMiles = 3958.8;  // mean Earth radius

double toRadians(double degrees) { return degrees * kPi / 180.0; }
double toDegrees(double radians) { return radians * 180.0 / kPi; }

}  // namespace

double distanceMiles(Coordinates a, Coordinates b) {
  const double lat1 = toRadians(a.lat);
  const double lat2 = toRadians(b.lat);
  const double dLat = lat2 - lat1;
  const double dLon = toRadians(b.lon - a.lon);

  const double h = std::sin(dLat / 2) * std::sin(dLat / 2) +
                   std::cos(lat1) * std::cos(lat2) *
                       std::sin(dLon / 2) * std::sin(dLon / 2);
  // Clamp to guard against tiny floating-point overshoot above 1.
  return 2 * kEarthRadiusMiles * std::asin(std::sqrt(std::min(1.0, h)));
}

Coordinates midpoint(Coordinates a, Coordinates b) {
  // Average the two points as 3D unit vectors, then project back onto the
  // sphere. Works for any pair of points that are not exact antipodes.
  const double lat1 = toRadians(a.lat), lon1 = toRadians(a.lon);
  const double lat2 = toRadians(b.lat), lon2 = toRadians(b.lon);

  const double x = std::cos(lat1) * std::cos(lon1) + std::cos(lat2) * std::cos(lon2);
  const double y = std::cos(lat1) * std::sin(lon1) + std::cos(lat2) * std::sin(lon2);
  const double z = std::sin(lat1) + std::sin(lat2);

  const double lat = std::atan2(z, std::sqrt(x * x + y * y));
  const double lon = std::atan2(y, x);
  return Coordinates(toDegrees(lat), toDegrees(lon));
}
