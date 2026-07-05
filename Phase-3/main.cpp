#include "../Phase-1/Graph.hpp"
#include "../Phase-1/GraphLoader.hpp"
#include "../Phase-1/ShortestPath.hpp"
#include "../Phase-1/third_party/json.hpp"

#include <iostream>
#include <fstream>
#include <chrono>

using json = nlohmann::json;

// TODO(Phase 3): Delivery scheduling (TSP-with-pickup-and-delivery variant).
//   Input: orders [{order_id, pickup, dropoff}], fleet {num_delievery_guys, depot_node}
//   Output: assignments [{driver_id, route, order_ids}], metrics {total_delivery_time_s}
//
// Suggested approach:
//   1. Precompute all-pairs shortest distances/times among {depot, all pickups, all dropoffs}
//      (this is a small set vs. the full graph -- run Dijkstra from each of these nodes,
//      or use landmark-based approximate distances if the set is large).
//   2. Build an initial assignment: cluster orders across drivers (e.g. by proximity /
//      greedy insertion), then solve each driver's pickup-delivery ordering with a
//      precedence-constrained heuristic (nearest neighbor + 2-opt / Or-opt respecting
//      "pickup before dropoff").
//   3. Two objectives to compare, per spec: sum of completion times vs. max completion time.
//   4. Bonus research ideas (>=3 marks): cancellations mid-route, restaurant prep time,
//      prioritizing by order value, driver breakdowns/rerouting, etc. -- pick a few,
//      implement, and analyze in the report.

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: ./phase3 <graph.json> <queries.json> <output.json>\n";
        return 1;
    }
    Graph g = loadGraph(argv[1]);

    std::ifstream qin(argv[2]);
    json qj; qin >> qj;

    // TODO: parse orders + fleet, run scheduling, build assignments + metrics.
    json out;
    out["assignments"] = json::array();
    out["metrics"] = { {"total_delivery_time_s", 0.0} };

    std::ofstream fout(argv[3]);
    fout << out.dump(2);
    return 0;
}
