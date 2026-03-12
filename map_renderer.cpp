#include "map_renderer.h"

std::optional<svg::Polyline> MapRenderer::CreateRouteLine(std::string_view name) {
    svg::Polyline polyline;

    if (!projector_.has_value()) {
        return std::nullopt;
    }
    const auto& projector = projector_.value();

    const auto* route = catalogue_.FindRouteByName(name);
    if (!route) {
        return std::nullopt;
    }

    auto stations = route->GetStations();
    if (stations.empty()) {
        return std::nullopt;
    }

    for (const auto* station : stations) {
        polyline.AddPoint(projector(station->GetCoordinates()));
    }

    if (!route->GetRoundtrip() && stations.size() > 1) {
        for (auto it = std::prev(stations.end(), 2); it != stations.begin(); --it) {
            polyline.AddPoint(projector((*it)->GetCoordinates()));
        }
        polyline.AddPoint(projector(stations.front()->GetCoordinates()));
    }
    return polyline;
}

void MapRenderer::AddRoutesPolyline(const std::vector<std::string_view>& routes_name, svg::Document& doc) {
    size_t color_count = 0;
    for (const auto name : routes_name) {
        auto polyline = CreateRouteLine(name);
        if (polyline.has_value()) {
            doc.Add(polyline.value()
                .SetStrokeColor(render_settings_.color_palette[color_count])
                .SetStrokeWidth(render_settings_.line_width)
                .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
                .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND)
                .SetFillColor(std::string("none"))
            );
            if (color_count == render_settings_.color_palette.size() - 1) {
                color_count = 0;
            }
            else {
                ++color_count;
            }
        }
    }
}

void MapRenderer::AddRoutesName(const std::vector<std::string_view>& routes_name, svg::Document& doc) {
    if (!projector_.has_value()) {
        return;
    }
    const auto& projector = projector_.value();
    size_t color_count = 0;
    svg::Text front_text;
    front_text
        .SetOffset(render_settings_.bus_label_offset)
        .SetFontSize(render_settings_.bus_label_font_size)
        .SetFontFamily("Verdana")
        .SetFontWeight("bold");
    svg::Text underlayer_text = front_text;
    underlayer_text
        .SetFillColor(render_settings_.underlayer_color)
        .SetStrokeColor(render_settings_.underlayer_color)
        .SetStrokeWidth(render_settings_.underlayer_width)
        .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
        .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);
    for (const auto name : routes_name) {
        const auto* route = catalogue_.FindRouteByName(name);
        svg::Point position = projector(route->GetStations().front()->GetCoordinates());
        doc.Add(underlayer_text
            .SetData(std::string(name))
            .SetPosition(position)
        );
        doc.Add(front_text
            .SetData(std::string(name))
            .SetPosition(position)
            .SetFillColor(render_settings_.color_palette[color_count])
        );
        if (!route->GetRoundtrip() 
            && route->GetStations().front() != route->GetStations().back()) 
        {
            position = projector(route->GetStations().back()->GetCoordinates());
            doc.Add(underlayer_text.SetPosition(position));
            doc.Add(front_text.SetPosition(position));
        }
        if (color_count == render_settings_.color_palette.size() - 1) {
            color_count = 0;
        }
        else {
            ++color_count;
        }
    }
}

void MapRenderer::AddStationsCircles(const std::vector<std::string_view>& stations_name, svg::Document& doc) {
    if (!projector_.has_value()) {
        return;
    }
    const auto& projector = projector_.value();
    svg::Circle circle;
    circle
        .SetRadius(render_settings_.stop_radius)
        .SetFillColor("white");
    for (const auto& name : stations_name) {
        doc.Add(circle.SetCenter(projector(catalogue_.FindStationByName(name)->GetCoordinates())));
    }
}

void MapRenderer::AddStationsName(const std::vector<std::string_view>& stations_name, svg::Document& doc) {
    if (!projector_.has_value()) {
        return;
    }
    const auto& projector = projector_.value();

    svg::Text front_text;
    front_text
        .SetOffset(render_settings_.stop_label_offset)
        .SetFontSize(render_settings_.stop_label_font_size)
        .SetFontFamily("Verdana");
    svg::Text underlayer_text = front_text;
    underlayer_text
        .SetFillColor(render_settings_.underlayer_color)
        .SetStrokeColor(render_settings_.underlayer_color)
        .SetStrokeWidth(render_settings_.underlayer_width)
        .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
        .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);
    front_text.SetFillColor("black");
    for (auto name : stations_name) {
        auto position = projector(catalogue_.FindStationByName(name)->GetCoordinates());
        underlayer_text
            .SetData(std::string(name))
            .SetPosition(position);
        doc.Add(underlayer_text);
        front_text
            .SetData(std::string(name))
            .SetPosition(position);
        doc.Add(front_text);
    }   
}

void MapRenderer::Print(std::ostream& out) {
    svg::Document doc;

    std::vector<std::string_view> routes_name;
    for (const auto& route : catalogue_.GetRouteStorage()) {
        if (route.GetUniqueCount() > 0) {
            routes_name.emplace_back(route.GetName());
        }  
    }
    std::sort(routes_name.begin(), routes_name.end());
    AddRoutesPolyline(routes_name, doc);
    AddRoutesName(routes_name, doc);

    std::vector<std::string_view> stations_name;
    for (const auto& station : catalogue_.GetStationStorage()) {
        if (catalogue_.GetRoutesForStation(station.GetName())) {
            stations_name.emplace_back(station.GetName());
        }
    }
    std::sort(stations_name.begin(), stations_name.end());
    AddStationsCircles(stations_name, doc);
    AddStationsName(stations_name, doc);

    doc.Render(out);
}

SphereProjector MapRenderer::MakeProjector() const {
    std::vector<geo::Coordinates> coordinates;
    for (const auto& station : catalogue_.GetStationStorage()) {
        if (catalogue_.GetRoutesForStation(station.GetName())) {
            coordinates.emplace_back(station.GetCoordinates());
        }
    }
    return SphereProjector(
        coordinates.begin(),
        coordinates.end(),
        render_settings_.width,
        render_settings_.height,
        render_settings_.padding
    );
}


