#include <string>
#include "json_reader.h"
#include <iostream>
#include <fstream>

using namespace std;

int main() {
    transport::TransportCatalogue catalogue;

    ifstream json_input_file("Input.json");
    ofstream json_output_file("Out.json");
    ofstream svg_file("Out.svg");
    
    JsonReader reader(catalogue);
    if (reader.LoadFromStream(json_input_file)) {
        RenderSettings settings;
        reader.ApplyRenderSettings(settings);
        MapRenderer map_renderer(catalogue, settings);
        reader.OutputStatRequestsAsJson(map_renderer, json_output_file);
        map_renderer.Print(svg_file);
    }
    json_input_file.close();
    json_output_file.close();
    svg_file.close();
}