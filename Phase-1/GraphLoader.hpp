#pragma once
#include "Graph.hpp"
#include "third_party/json.hpp" // grab from https://github.com/nlohmann/json (single header)
#include <fstream>

using json = nlohmann::json;

// Parses graph.json (see project appendix, section 3) into a Graph.
// Two-way edges in the input are expanded into two directed Edge entries
// that share the same original "id" is NOT possible (ids must be unique),
// so for a two-way edge we synthesize a second internal id: (-e.id) is
// reserved for the reverse direction. Adjust if your grader needs both
// directions addressable by the *same* id (spec doesn't require that).
inline Graph loadGraph(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open graph file: " + path);
    json j; in >> j;

    Graph g;
    int n = j["meta"]["nodes"].get<int>();
    g.resizeNodes(n);

    for (auto& jn : j["nodes"]) {
        Node node;
        node.id = jn.at("id").get<int>();
        node.lat = jn.at("lat").get<double>();
        node.lon = jn.at("lon").get<double>();
        if (jn.contains("pois")) {
            for (auto& p : jn["pois"]) node.pois.push_back(p.get<std::string>());
        }
        g.addNode(node);
    }

    for (auto& je : j["edges"]) {
        Edge e;
        e.id = je.at("id").get<int>();
        e.u = je.at("u").get<int>();
        e.v = je.at("v").get<int>();
        e.length = je.at("length").get<double>();
        e.average_time = je.value("average_time", e.length > 0 ? e.length : 0.0);
        if (je.contains("speed_profile")) {
            for (auto& s : je["speed_profile"]) e.speed_profile.push_back(s.get<double>());
        }
        e.road_type = roadTypeFromString(je.value("road_type", std::string("local")));
        bool oneway = je.value("oneway", false);

        e.removed = false;
        g.addDirectedEdge(e);

        if (!oneway) {
            Edge rev = e;
            rev.id = -e.id; // synthetic reverse id; see note above
            rev.u = e.v;
            rev.v = e.u;
            g.addDirectedEdge(rev);
        }
    }

    return g;
}
