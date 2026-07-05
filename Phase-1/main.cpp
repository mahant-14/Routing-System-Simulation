#include "Graph.hpp"
#include "GraphLoader.hpp"
#include "ShortestPath.hpp"
#include "KNN.hpp"
#include "third_party/json.hpp"

#include <iostream>
#include <fstream>
#include <chrono>

using json = nlohmann::json;

static Graph::EdgePatch parsePatch(const json& jpatch) {
    Graph::EdgePatch patch;
    if (jpatch.contains("length")) patch.length = jpatch["length"].get<double>();
    if (jpatch.contains("average_time")) patch.average_time = jpatch["average_time"].get<double>();
    if (jpatch.contains("speed_profile")) {
        std::vector<double> sp;
        for (auto& s : jpatch["speed_profile"]) sp.push_back(s.get<double>());
        patch.speed_profile = sp;
    }
    if (jpatch.contains("road_type")) patch.road_type = roadTypeFromString(jpatch["road_type"].get<std::string>());
    return patch;
}

static PathConstraints parseConstraints(const json& jc) {
    PathConstraints c;
    if (jc.contains("forbidden_nodes")) {
        for (auto& n : jc["forbidden_nodes"]) c.forbidden_nodes.insert(n.get<int>());
    }
    if (jc.contains("forbidden_road_types")) {
        for (auto& r : jc["forbidden_road_types"]) c.forbidden_road_types.insert(roadTypeFromString(r.get<std::string>()));
    }
    return c;
}

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: ./phase1 <graph.json> <queries.json> <output.json>\n";
        return 1;
    }

    Graph g = loadGraph(argv[1]);

    std::ifstream qin(argv[2]);
    if (!qin) { std::cerr << "Cannot open queries file\n"; return 1; }
    json qj; qin >> qj;

    json out;
    out["meta"] = qj.value("meta", json::object());
    out["results"] = json::array();

    for (auto& ev : qj["events"]) {
        auto t0 = std::chrono::steady_clock::now();
        json result;
        int id = ev.value("id", -1);

        try {
            std::string type = ev.at("type").get<std::string>();

            if (type == "remove_edge") {
                bool done = g.removeEdge(ev.at("edge_id").get<int>());
                result = { {"id", id}, {"done", done} };

            } else if (type == "modify_edge") {
                Graph::EdgePatch patch = ev.contains("patch") ? parsePatch(ev["patch"]) : Graph::EdgePatch{};
                bool done = g.modifyEdge(ev.at("edge_id").get<int>(), patch);
                result = { {"id", id}, {"done", done} };

            } else if (type == "shortest_path") {
                int source = ev.at("source").get<int>();
                int target = ev.at("target").get<int>();
                std::string mode = ev.at("mode").get<std::string>();
                PathConstraints c = ev.contains("constraints") ? parseConstraints(ev["constraints"]) : PathConstraints{};

                PathResult r = shortestPath(g, source, target, mode, c);
                if (!r.possible) {
                    result = { {"id", id}, {"possible", false} };
                } else {
                    std::string field = (mode == "time") ? "minimum_time" : "minimum_distance";
                    result = { {"id", id}, {"possible", true}, {field, r.cost}, {"path", r.path} };
                }

            } else if (type == "knn") {
                std::string poi = ev.at("poi").get<std::string>();
                double lat = ev.at("query_point").at("lat").get<double>();
                double lon = ev.at("query_point").at("lon").get<double>();
                int k = ev.at("k").get<int>();
                std::string metric = ev.at("metric").get<std::string>();

                std::vector<int> nodesOut = (metric == "euclidean")
                    ? knnEuclidean(g, lat, lon, poi, k)
                    : knnShortestPath(g, lat, lon, poi, k);

                result = { {"id", id}, {"nodes", nodesOut} };

            } else {
                result = { {"id", id}, {"error", "unknown_type"} };
            }
        } catch (const std::exception& e) {
            // Per spec: never let one bad query crash the whole run.
            result = { {"id", id}, {"error", std::string(e.what())} };
        }

        auto t1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        result["processing_time"] = ms;

        out["results"].push_back(result);
    }

    std::ofstream fout(argv[3]);
    fout << out.dump(2);
    return 0;
}
