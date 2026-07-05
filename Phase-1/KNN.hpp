#pragma once
#include "Graph.hpp"
#include "ShortestPath.hpp"
#include <algorithm>
#include <cctype>

inline std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); });
    return s;
}

inline std::vector<int> poiNodes(const Graph& g, const std::string& poiTypeRaw) {
    std::string poiType = toLower(poiTypeRaw);
    std::vector<int> out;
    for (const auto& node : g.nodes) {
        for (const auto& p : node.pois) {
            if (toLower(p) == poiType) { out.push_back(node.id); break; }
        }
    }
    return out;
}

// Nearest single node to an arbitrary (lat, lon) query point -- used as the
// "you" location for shortest-path-metric KNN, since queries are given as
// lat/lon, not node ids.
inline int nearestNode(const Graph& g, double lat, double lon) {
    int best = -1;
    double bestD = std::numeric_limits<double>::infinity();
    for (const auto& node : g.nodes) {
        double dx = node.lat - lat, dy = node.lon - lon;
        double d = dx * dx + dy * dy;
        if (d < bestD) { bestD = d; best = node.id; }
    }
    return best;
}

inline std::vector<int> knnEuclidean(const Graph& g, double lat, double lon,
                                      const std::string& poiType, int k) {
    auto candidates = poiNodes(g, poiType);
    std::sort(candidates.begin(), candidates.end(), [&](int a, int b) {
        double da = (g.nodes[a].lat - lat) * (g.nodes[a].lat - lat) + (g.nodes[a].lon - lon) * (g.nodes[a].lon - lon);
        double db = (g.nodes[b].lat - lat) * (g.nodes[b].lat - lat) + (g.nodes[b].lon - lon) * (g.nodes[b].lon - lon);
        return da < db;
    });
    if ((int)candidates.size() > k) candidates.resize(k);
    return candidates;
}

// Uses shortest-path *distance* (not time) from the nearest graph node to
// the query point, to each POI node of the requested type; returns k closest.
// NOTE: naive version runs single-source Dijkstra restricted to distance mode
// from the start node once, then sorts POI nodes by resulting dist[] -- O((V+E)logV).
inline std::vector<int> knnShortestPath(const Graph& g, double lat, double lon,
                                         const std::string& poiType, int k) {
    int start = nearestNode(g, lat, lon);
    auto candidates = poiNodes(g, poiType);

    // Single-source Dijkstra (distance mode) from `start` to get dist to all nodes.
    int n = (int)g.nodes.size();
    std::vector<double> dist(n, std::numeric_limits<double>::infinity());
    std::priority_queue<std::pair<double,int>, std::vector<std::pair<double,int>>, std::greater<>> pq;
    dist[start] = 0.0;
    pq.push({0.0, start});
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d > dist[u]) continue;
        for (int eid : g.adj[u]) {
            const Edge& e = g.edgesById.at(eid);
            if (e.removed) continue;
            double nd = d + e.length;
            if (nd < dist[e.v]) { dist[e.v] = nd; pq.push({nd, e.v}); }
        }
    }

    std::vector<int> reachable;
    for (int c : candidates) if (std::isfinite(dist[c])) reachable.push_back(c);
    std::sort(reachable.begin(), reachable.end(), [&](int a, int b){ return dist[a] < dist[b]; });
    if ((int)reachable.size() > k) reachable.resize(k);
    return reachable;
}
