#include "transport_catalogue.h"

namespace transport {

	//реализация Station
	Station::Station(std::string name, geo::Coordinates coordinates)
		: name_(std::move(name)), coordinates_(coordinates) {
	}

	std::string_view Station::GetName() const {
		return name_;
	}

	geo::Coordinates Station::GetCoordinates() const {
		return coordinates_;
	}

	//реализация Route
	Route::Route(std::string name, std::deque<const Station*> stations, size_t unique_count, double geographycal_length, double practical_length) :
		name_(std::move(name)),
		stations_(std::move(stations)),
		unique_station_count_(unique_count),
		route_geographycal_length_(geographycal_length),
		route_practical_length_(practical_length) {
	}

	std::string_view Route::GetName() const {
		return name_;
	}

	size_t Route::GetStopsCount() const {
		if (is_roundtrip) {
			return stations_.size();
		}
		else {
			return stations_.size() * 2 - 1;
		}
	}

	size_t Route::GetUniqueCount() const {
		return unique_station_count_;
	}

	double Route::GetPracticalLength() const {
		return route_practical_length_;
	}

	double Route::GetGeographycalLength() const {
		return route_geographycal_length_;
	}

	double Route::GetCurvature() const {
		if (route_geographycal_length_ == 0.0) {
			throw std::invalid_argument("Geographical length is zero, cannot calculate curvature");
		}
		return route_practical_length_ / route_geographycal_length_;
	}

	void Route::SetRoundtrip(bool value) {
		is_roundtrip = value;
	}

	bool Route::GetRoundtrip() const {
		return is_roundtrip;
	}

	std::deque<const Station*> Route::GetStations() const {
		return stations_;
	}

	//реализация TransportCatalogue
	void TransportCatalogue::AddStation(const std::string& name, const geo::Coordinates& coordinates) {
		auto& station = station_storage_.emplace_back(name, coordinates);
		station_base_[station.GetName()] = &station;
	}

	void TransportCatalogue::AddRoute(const std::string& name, const std::vector<std::string_view>& vec_stations, bool roundtrip) {
		std::deque<const Station*> stations;
		for (const auto station_name : vec_stations) {
			assert(station_base_.find(station_name) != station_base_.end() && "Нет такой станции");
			stations.push_back(station_base_[station_name]);
		}

		double geographycal_distance = 0.;
		double practical_distance = 0.;
		for (size_t i = 0; i < stations.size() - 1; ++i) {
			geographycal_distance += CalculateDistance(stations[i], stations[i + 1]);
			auto it = practical_distance_matrix_.find({ stations[i], stations[i + 1] });
			if (it != practical_distance_matrix_.end()) {
				practical_distance += it->second;
			}
			else {
				practical_distance += CalculateDistance(stations[i], stations[i + 1]);
			}
		}
		if (!roundtrip) {
			for (size_t i = stations.size() - 1; i > 0; --i) {
				auto it = practical_distance_matrix_.find({ stations[i], stations[i - 1] });
				if (it != practical_distance_matrix_.end()) {
					practical_distance += it->second;
				}
				else {
					practical_distance += CalculateDistance(stations[i], stations[i - 1]);
				}
			}
			geographycal_distance *= 2;
		}

		std::set<const Station*> unique_elements(stations.begin(), stations.end());

		Route& route = route_storage_.emplace_back(name, std::move(stations), unique_elements.size(), geographycal_distance, practical_distance);
		route_base_[route.GetName()] = &route;
		route.SetRoundtrip(roundtrip);

		for (const auto& station : unique_elements) {
			station_to_routes_[station->GetName()].insert(route.GetName());
		}
	}

	const Route* TransportCatalogue::FindRouteByName(std::string_view name) const {
		auto it = route_base_.find(name);
		if (it != route_base_.end()) {
			return it->second;
		}
		return nullptr;
	}

	const Station* TransportCatalogue::FindStationByName(std::string_view name) const {
		auto it = station_base_.find(name);
		if (it != station_base_.end()) {
			return it->second;
		}
		return nullptr;
	}

	const std::set<std::string_view>* TransportCatalogue::GetRoutesForStation(std::string_view station_name) const {
		auto it = station_to_routes_.find(station_name);
		if (it != station_to_routes_.end()) {
			return &it->second;
		}
		return nullptr;
	}

	void TransportCatalogue::AddPracticalDistanceToMap(const Station* lhs, const Station* rhs, double distance) {
		practical_distance_matrix_[{lhs, rhs}] = distance;
		if (!practical_distance_matrix_.contains({ rhs, lhs })) {
			practical_distance_matrix_[{rhs, lhs}] = distance;
		}
	}

	double TransportCatalogue::CalculateDistance(const Station* lhs, const Station* rhs) {
		std::pair<const Station*, const Station*> pair;
		if (lhs < rhs) {
			pair = { lhs, rhs };
		}
		else {
			pair = { rhs, lhs };
		}

		if (distance_matrix_.contains(pair)) {
			return distance_matrix_[pair];
		}

		double dist = ComputeDistance(lhs->GetCoordinates(), rhs->GetCoordinates());
		distance_matrix_[pair] = dist;
		return dist;
	}

	//хешер для матрицы расстояний TransportCatalogue
	std::size_t TransportCatalogue::PairHash::operator()(const std::pair<const Station*, const Station*>& p) const {
		std::hash<const Station*> hasher;
		return hasher(p.first) ^ (hasher(p.second) << 1);
	}

} //Transport








