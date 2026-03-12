#include "json_reader.h"

bool JsonReader::LoadFromStream(std::istream& input) {
    if (!input) {
        return false;
    }
    try {
        json::Document doc = json::Load(input);
        if (doc.GetRoot().AsMap().contains("base_requests") &&
            doc.GetRoot().AsMap().contains("stat_requests")) {
            doc_ = std::move(doc);
            AddDataToBase();
            return true;
        }
        return false;
    }
    catch (...) {
        return false;
    }
}

static json::Dict::const_iterator RequireField(
    const json::Dict& obj,
    const std::string& key,
    const std::string& error_msg
) {
    auto it = obj.find(key);
    if (it == obj.end()) {
        throw std::runtime_error(error_msg);
    }
    return it;
}


//------------ AddDataToBase---------------

void JsonReader::AddDataToBase() {
    const json::Node& root = doc_.GetRoot();
    if (!root.IsMap()) {
        throw std::invalid_argument("JSON root must be an object (map)");
    }

    std::unordered_map<std::string_view, const json::Dict*> distances_map;
    std::unordered_map<std::string, std::pair<std::vector<std::string_view>, bool>> bus_requests;
    const json::Dict& root_map = root.AsMap();
    auto it = root_map.find("base_requests");
    if (it != root_map.end()) {
        const json::Node& base_requests = it->second;
        for (const auto& request : base_requests.AsArray()) {
            const json::Dict& req_as_map = request.AsMap();
            auto type = RequireField(req_as_map, "type", "Missing 'type' in base_request");
            if (type->second.AsString() == "Stop") {
                ProcessStopRequest(req_as_map, distances_map);
            }
            else if (type->second.AsString() == "Bus") {
                ProcessBusRequest(req_as_map, bus_requests);
            }
            else {
                throw std::runtime_error("Incorrect type");
            }
        }
        ApplyStopDistances(distances_map);
        AddRoutesToCatalogue(bus_requests);
    }
}

void JsonReader::ProcessStopRequest(
    const json::Dict& request, 
    std::unordered_map<std::string_view, 
    const json::Dict*>& distances_map
) {
    auto name = RequireField(request, "name", "Missing 'name' in base_request");
    auto latitude = RequireField(request, "latitude", "Missing 'latitude' in base_request");
    auto longitude = RequireField(request, "longitude", "Missing 'longitude' in base_request");
    auto road_distances = request.find("road_distances");
    catalogue_.AddStation(name->second.AsString(), { latitude->second.AsDouble(), longitude->second.AsDouble() });
    if (road_distances != request.end()) {
        distances_map[name->second.AsString()] = &road_distances->second.AsMap();
    }
}

void JsonReader::ProcessBusRequest(
    const json::Dict& request,
    std::unordered_map<std::string, std::pair<std::vector<std::string_view>, bool>>& bus_requests
) {
    auto name = RequireField(request, "name", "Missing 'name' in base_request");
    auto stops = RequireField(request, "stops", "Missing 'stops' in base_request");
    auto is_roundtrip = RequireField(request, "is_roundtrip", "Missing 'is_roundtrip' in base_request");

    const std::string& bus_name = name->second.AsString();
    std::vector<std::string_view> stops_list;
    for (const auto& stop : stops->second.AsArray()) {
        stops_list.emplace_back(stop.AsString());
    }
    bus_requests[bus_name] = { std::move(stops_list), is_roundtrip->second.AsBool() };
}

void JsonReader::ApplyStopDistances(
    const std::unordered_map<std::string_view,
    const json::Dict*>& distances_map
) {
    for (const auto& [stop_name, distances] : distances_map) {
        const transport::Station* lhs = catalogue_.FindStationByName(stop_name);
        if (!lhs) continue;

        for (const auto& [neighbor_name, distance_node] : *distances) {
            const transport::Station* rhs = catalogue_.FindStationByName(neighbor_name);
            if (!rhs) continue;
            catalogue_.AddPracticalDistanceToMap(lhs, rhs, distance_node.AsDouble());
        }
    }
}

void JsonReader::AddRoutesToCatalogue(std::unordered_map<std::string, std::pair<std::vector<std::string_view>, bool>>& bus_requests) {
    for (auto& [bus_name, stops] : bus_requests) {
        catalogue_.AddRoute(std::move(bus_name), stops.first, stops.second);
    }
}

//-----------------------------end AddDataToBase---------------------------------


//-----------------------------OutputStatRequestsAsJson--------------------------
void AddErrorMessageToPrint(json::Builder& result, const json::Node& id) {
    result
        .StartDict()
            .Key("error_message").Value(std::string("not found"))
            .Key("request_id").Value(id)
        .EndDict();
}

void JsonReader::AddStopToPrint(
    json::Builder& result,
    const json::Dict& request,
    const json::Node& id
) {
    auto name = RequireField(request, "name", "Missing 'name' in stat_request");
    const auto* station = catalogue_.FindStationByName(name->second.AsString());
    if (station) {
        json::Array buses;
        const auto* routes = catalogue_.GetRoutesForStation(station->GetName());
        if (routes) {
            for (const auto& bus_name : *routes) {
                buses.emplace_back(std::string(bus_name));
            }
        }
        result
            .StartDict()
                .Key("buses").Value(std::move(buses))
                .Key("request_id").Value(id)
            .EndDict();
    }
    else {
        AddErrorMessageToPrint(result, id);
    }
}

void JsonReader::AddBusToPrint(
    json::Builder& result,
    const json::Dict& request,
    const json::Node& id
) {
    auto name = RequireField(request, "name", "Missing 'name' in stat_request");
    const transport::Route* bus = catalogue_.FindRouteByName(name->second.AsString());
    if (bus) {
        result
            .StartDict()
                .Key("request_id").Value(id)
                .Key("curvature").Value(bus->GetCurvature())
                .Key("route_length").Value(bus->GetPracticalLength())
                .Key("stop_count").Value(static_cast<int>(bus->GetStopsCount()))
                .Key("unique_stop_count").Value(static_cast<int>(bus->GetUniqueCount()))
            .EndDict();
    }
    else {
        AddErrorMessageToPrint(result, id);
    }
}

JsonReader& JsonReader::OutputStatRequestsAsJson(MapRenderer& map_renderer, std::ostream& out) {
    const json::Node& root = doc_.GetRoot();
    if (!root.IsMap()) {
        return *this;
    }

    json::Builder result;
    result.StartArray(); {
        const json::Dict& root_map = root.AsMap();
        auto it = root_map.find("stat_requests");
        if (it != root_map.end()) {
            const json::Node& stat_requests = it->second;
            for (const auto& request : stat_requests.AsArray()) {
                const json::Dict& req_as_map = request.AsMap();
                auto id = RequireField(req_as_map, "id", "Missing 'id' in stat_request");
                auto type = RequireField(req_as_map, "type", "Missing 'type' in stat_request");

                if (type->second.AsString() == "Stop") {
                    AddStopToPrint(result, req_as_map, id->second);
                }
                else if (type->second.AsString() == "Bus") {
                    AddBusToPrint(result, req_as_map, id->second);
                }
                else if (type->second.AsString() == "Map") {
                    std::ostringstream out;
                    map_renderer.Print(out);
                    result
                        .StartDict()
                            .Key("request_id").Value(id->second)
                            .Key("map").Value(out.str())
                        .EndDict();
                }
                else {
                    throw std::runtime_error("Incorrect type");
                }
            }
        }
    } result.EndArray();
    json::Print(json::Document{ result.Build()}, out);
    return *this;
}

//-----------------------------end OutputStatRequestsAsJson--------------------------


//-----------------------------ApplyRenderSettings-----------------------------------

svg::Color ConvertNodeToColor(const json::Node& node) {
    auto to_uint8 = [](int value) -> uint8_t {
        if (value < 0 || value > 255) {
            throw std::out_of_range("Color component must be in [0, 255]");
        }
        return static_cast<uint8_t>(value);
        };

    if (node.IsArray()) {
        const auto& offset_array = node.AsArray();
        if (offset_array.size() == 3) {
            return svg::Rgb{
                to_uint8(offset_array[0].AsInt()),
                to_uint8(offset_array[1].AsInt()),
                to_uint8(offset_array[2].AsInt())
            };
        }
        else if (offset_array.size() == 4) {
            return svg::Rgba(
                to_uint8(offset_array[0].AsInt()),
                to_uint8(offset_array[1].AsInt()),
                to_uint8(offset_array[2].AsInt()),
                offset_array[3].AsDouble()
            );
        }
        else {
            throw std::runtime_error("incorrect color array");
        }
    }
    else if (node.IsString()) {
        return node.AsString();
    }
    else {
        return svg::NoneColor;
    }
}

svg::Point ParsePoint(const json::Node& node) {
    const auto& arr = node.AsArray();
    if (arr.size() != 2) {
        throw std::runtime_error("Point must have 2 elements");
    }
    return svg::Point{
        arr[0].AsDouble(),
        arr[1].AsDouble()
    };
}

JsonReader& JsonReader::ApplyRenderSettings(RenderSettings& settings) {
    const json::Dict& root_map = doc_.GetRoot().AsMap();
    auto it = root_map.find("render_settings");
    if (it != root_map.end()) {
        const auto& settings_map = it->second.AsMap();

        auto value = settings_map.find("width");
        if (value != settings_map.end()) {
            settings.width = value->second.AsDouble();
        }

        value = settings_map.find("height");
        if (value != settings_map.end()) {
            settings.height = value->second.AsDouble();
        }

        value = settings_map.find("padding");
        if (value != settings_map.end()) {
            settings.padding = value->second.AsDouble();
        }

        value = settings_map.find("line_width");
        if (value != settings_map.end()) {
            settings.line_width = value->second.AsDouble();
        }

        value = settings_map.find("stop_radius");
        if (value != settings_map.end()) {
            settings.stop_radius = value->second.AsDouble();
        }

        value = settings_map.find("bus_label_font_size");
        if (value != settings_map.end()) {
            settings.bus_label_font_size = value->second.AsInt();
        }

        value = settings_map.find("bus_label_offset");
        if (value != settings_map.end()) {
            settings.bus_label_offset = ParsePoint(value->second);
        }

        value = settings_map.find("stop_label_font_size");
        if (value != settings_map.end()) {
            settings.stop_label_font_size = value->second.AsInt();
        }

        value = settings_map.find("stop_label_offset");
        if (value != settings_map.end()) {
            settings.stop_label_offset = ParsePoint(value->second);
        }

        value = settings_map.find("underlayer_color");
        if (value != settings_map.end()) {
            settings.underlayer_color = ConvertNodeToColor(value->second);
        }

        value = settings_map.find("underlayer_width");
        if (value != settings_map.end()) {
            settings.underlayer_width = value->second.AsDouble();
        }

        value = settings_map.find("color_palette");
        if (value != settings_map.end()) {
            std::vector<svg::Color> result_vector;
            for (const auto& color : value->second.AsArray()) {
                result_vector.emplace_back(ConvertNodeToColor(color));
            }
            settings.color_palette = std::move(result_vector);
        }
    }
    return *this;
}

//-----------------------------end ApplyRenderSettings-----------------------------------
