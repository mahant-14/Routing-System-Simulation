#pragma once
#include "Graph.hpp"
#include <queue>
#include <vector>
#include <unordered_set>

struct PathConstraints {
    std::unordered_set<int> forbidden_nodes;
    std::unordered_set<RoadType> forbidden_road_types;
};

struct PathResult {
    bool possible = false;
    double cost = 0.0;           // distance (m) or time (s) depending on mode
    std::vector<int> path;       // node ids, source -> target
};

// mode: "distance" -> edge weight = length (meters), classic Dijkstra.
// mode: "time"     -> edge weight is time-dependent (speed_profile), so we
//                     need a label-correcting approach where the weight of
//                     an edge depends on the elapsed time when we *arrive*
//                     at its tail node. Dijkstra still works here because
//                     travel time is non-negative and speeds are always >0,
//                     so shortest arrival time is still optimally substructured
//                     (a classic time-dependent shortest path / TDSP result,
//                     valid under the FIFO/non-overtaking assumption).
inline PathResult shortestPath(const Graph& g, int source, int target,
                                const std::string& mode,
                                const PathConstraints& c = {}) {
    int n = (int)g.nodes.size();
    std::vector<double> dist(n, std::numeric_limits<double>::infinity());
    std::vector<int> prevNode(n, -1);
    std::vector<int> prevEdge(n, -1);

    if (c.forbidden_nodes.count(source) || c.forbidden_nodes.count(target)) {
        return {}; // possible=false
    }

    using PQItem = std::pair<double, int>; // (dist, node)
    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<>> pq;
    dist[source] = 0.0;
    pq.push({0.0, source});

    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d > dist[u]) continue;
        if (u == target) break;

        for (int eid : g.adj[u]) {
            const Edge& e = g.edgesById.at(eid);
            if (e.removed) continue;
            if (c.forbidden_nodes.count(e.v)) continue;
            if (c.forbidden_road_types.count(e.road_type)) continue;

            double w;
            if (mode == "distance") {
                w = e.length;
            } else { // "time"
                double speed = Graph::speedAtElapsed(e, d); // d = elapsed time at u
                w = (speed > 1e-9) ? (e.length / speed) : e.average_time;
            }

            double nd = d + w;
            if (nd < dist[e.v]) {
                dist[e.v] = nd;
                prevNode[e.v] = u;
                prevEdge[e.v] = eid;
                pq.push({nd, e.v});
            }
        }
    }

    PathResult res;
    if (!std::isfinite(dist[target])) return res; // possible=false

    res.possible = true;
    res.cost = dist[target];
    std::vector<int> rev;
    for (int cur = target; cur != -1; cur = prevNode[cur]) {
        rev.push_back(cur);
        if (cur == source) break;
    }
    std::reverse(rev.begin(), rev.end());
    res.path = rev;
    return res;
}
