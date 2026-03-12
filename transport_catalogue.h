#pragma once
#include <unordered_map>
#include <vector>
#include <deque>
#include <set>
#include <utility>
#include <string_view>
#include <string>
#include <cassert>
#include <functional>
#include <optional>
#include "geo.h"
#include <stdexcept> 

namespace transport {

    class Station {
    public:
        Station(std::string name, geo::Coordinates coordinates);
        std::string_view GetName() const;
        geo::Coordinates GetCoordinates() const;

    private:
        std::string name_;
        geo::Coordinates coordinates_;
    };

    class Route {
    public:
        Route(std::string name, std::deque<const Station*> stations, size_t unique_count, double geographycal_length, double practical_length);
        std::string_view GetName() const;
        size_t GetStopsCount() const;
        size_t GetUniqueCount() const;
        double GetPracticalLength() const;
        double GetGeographycalLength() const;
        double GetCurvature() const;
        void SetRoundtrip(bool value);
        bool GetRoundtrip() const;
        std::deque<const Station*> GetStations() const;

    private:
        std::string name_;
        std::deque<const Station*> stations_;
        size_t unique_station_count_;
        double route_geographycal_length_;
        double route_practical_length_;
        bool is_roundtrip = false;
    };

    class TransportCatalogue {
    private:
        struct PairHash {
            std::size_t operator()(const std::pair<const Station*, const Station*>& p) const;
        };

        using DistanceMap = std::unordered_map<std::pair<const Station*, const Station*>, double, PairHash>;
        template<typename T>
        using MapToFind = std::unordered_map<std::string_view, T>;
        using RoutesOnStationMap = std::unordered_map<std::string_view, std::set<std::string_view>>;

    public:
        void AddStation(const std::string& name, const geo::Coordinates& coordinates);
        void AddRoute(const std::string& name, const std::vector<std::string_view>& vec_stations, bool roundtrip);
        const Route* FindRouteByName(std::string_view name) const;
        const Station* FindStationByName(std::string_view name) const;
        const std::set<std::string_view>* GetRoutesForStation(std::string_view station_name) const;
        void AddPracticalDistanceToMap(const Station* lhs, const Station* rhs, double distance);
        const std::deque<Station>& GetStationStorage() const {
            return station_storage_;
        }
        const std::deque<Route>& GetRouteStorage() const {
            return route_storage_;
        }

    private:
        double CalculateDistance(const Station* lhs, const Station* rhs);

        std::deque<Station> station_storage_;
        MapToFind<const Station*> station_base_;
        std::deque<Route> route_storage_;
        MapToFind<const Route*> route_base_;
        DistanceMap distance_matrix_;
        DistanceMap practical_distance_matrix_;
        RoutesOnStationMap station_to_routes_;
    };

} // namespace Transport
