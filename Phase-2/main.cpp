#include "../Phase-1/Graph.hpp"
#include "../Phase-1/GraphLoader.hpp"
#include "../Phase-1/ShortestPath.hpp"
#include "../Phase-1/third_party/json.hpp"

#include <iostream>
#include <fstream>
#include <chrono>

using json = nlohmann::json;

// TODO(Phase 2):
//   1. k_shortest_paths        -> Yen's algorithm (simple/loopless paths), k in [2,20],
//                                  graph capped at 5000 nodes/edges for this query type.
//   2. k_shortest_paths_heuristic -> shortest path first, then generate diverse
//                                  candidates and greedily pick k minimizing the
//                                  overlap/distance penalty described in the spec.
//   3. approx_shortest_path    -> batch of (source,target) pairs with a shared
//                                  time_budget_ms; needs to be >=10-20x faster than
//                                  exact Dijkstra (e.g. bidirectional Dijkstra with
//                                  landmarks/ALT, contraction hierarchies, or a
//                                  precomputed embedding + correction pass).
//                                  Must still process queries one by one (no batching).
//
// Reuse Graph.hpp / GraphLoader.hpp / ShortestPath.hpp from Phase-1 as the base;
// add new headers here, e.g. KShortestPaths.hpp, ApproxShortestPath.hpp.

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: ./phase2 <graph.json> <queries.json> <output.json>\n";
        return 1;
    }
    Graph g = loadGraph(argv[1]);

    std::ifstream qin(argv[2]);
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
            if (type == "k_shortest_paths") {
                // TODO: implement Yen's algorithm
                result = { {"id", id}, {"paths", json::array()} };
            } else if (type == "k_shortest_paths_heuristic") {
                // TODO: implement heuristic diverse k-shortest-paths
                result = { {"id", id}, {"paths", json::array()} };
            } else if (type == "approx_shortest_path") {
                // TODO: implement fast approximate distance oracle
                result = { {"id", id}, {"distances", json::array()} };
            } else {
                result = { {"id", id}, {"error", "unknown_type"} };
            }
        } catch (const std::exception& e) {
            result = { {"id", id}, {"error", std::string(e.what())} };
        }
        auto t1 = std::chrono::steady_clock::now();
        result["processing_time"] = std::chrono::duration<double, std::milli>(t1 - t0).count();
        out["results"].push_back(result);
    }

    std::ofstream fout(argv[3]);
    fout << out.dump(2);
    return 0;
}
