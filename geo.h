#pragma once

#include <cmath>

namespace geo {

    struct Coordinates {
        double lat;
        double lng;
        bool operator==(const Coordinates& other) const {
            return lat == other.lat && lng == other.lng;
        }
        bool operator!=(const Coordinates& other) const {
            return !(*this == other);
        }
    };

    inline double ComputeDistance(Coordinates from, Coordinates to) {
        using namespace std;
        if (from == to) {
            return 0;
        }
        static const double degrees_to_radians = 3.1415926535 / 180.;
        static const double earth_radius = 6371000.0;
        return acos(sin(from.lat * degrees_to_radians) * sin(to.lat * degrees_to_radians)
            + cos(from.lat * degrees_to_radians) * cos(to.lat * degrees_to_radians) * cos(abs(from.lng - to.lng) * degrees_to_radians)) * earth_radius;
    }

} // namespace geo

