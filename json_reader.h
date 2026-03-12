#pragma once

#include "json.h"
#include "transport_catalogue.h"
#include "map_renderer.h"
#include "json_builder.h"
#include <sstream>

class JsonReader {
public:
    JsonReader(transport::TransportCatalogue& catalogue) : catalogue_(catalogue) {};

    bool LoadFromStream(std::istream& input);
    JsonReader& OutputStatRequestsAsJson(MapRenderer& map_renderer, std::ostream& out);
    JsonReader& ApplyRenderSettings(RenderSettings& settings);

private: //methods
    void AddDataToBase();
    void ProcessStopRequest(const json::Dict& request, std::unordered_map<std::string_view, const json::Dict*>& distances_map);
    void ProcessBusRequest(const json::Dict& request, std::unordered_map<std::string, std::pair<std::vector<std::string_view>, bool>>& bus_requests);
    void ApplyStopDistances(const std::unordered_map<std::string_view, const json::Dict*>& distances_map);
    void AddRoutesToCatalogue(std::unordered_map<std::string, std::pair<std::vector<std::string_view>, bool>>& bus_requests);
    void AddStopToPrint(json::Builder& result, const json::Dict& request, const json::Node& id);
    void AddBusToPrint(json::Builder& result, const json::Dict& request, const json::Node& id);

private: //fields
    transport::TransportCatalogue& catalogue_;
    json::Document doc_ = json::Document{ json::Node{} };
};