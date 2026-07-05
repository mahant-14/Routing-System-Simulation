#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Core graph model for the routing project.
// Shared conceptually across Phase 1 / 2 / 3 (copy or symlink as needed,
// or better: keep one copy in a common/ folder and point includes there).
// ---------------------------------------------------------------------------

enum class RoadType { PRIMARY, SECONDARY, TERTIARY, LOCAL, EXPRESSWAY };
enum class POIType  { RESTAURANT, PETROL_STATION, HOSPITAL, PHARMACY, HOTEL, ATM };

inline RoadType roadTypeFromString(const std::string& s) {
    if (s == "primary") return RoadType::PRIMARY;
    if (s == "secondary") return RoadType::SECONDARY;
    if (s == "tertiary") return RoadType::TERTIARY;
    if (s == "local") return RoadType::LOCAL;
    if (s == "expressway") return RoadType::EXPRESSWAY;
    throw std::invalid_argument("Unknown road_type: " + s);
}

struct Node {
    int id;
    double lat, lon;
    std::vector<std::string> pois; // raw strings, normalize/lowercase on load
};

struct Edge {
    int id;
    int u, v;                 // directed: u -> v
    double length;            // meters
    double average_time;      // seconds (fallback)
    std::vector<double> speed_profile; // 96 slots, m/s (optional, phase1 only)
    RoadType road_type;
    bool removed = false;     // "soft delete" so it can be reopened

    bool hasSpeedProfile() const { return !speed_profile.empty(); }
};

// Adjacency-list directed graph. Undirected/two-way inputs must be expanded
// into two directed Edge entries at load time (one per direction).
class Graph {
public:
    std::vector<Node> nodes;                 // indexed by node id (0-based, contiguous per spec)
    std::unordered_map<int, Edge> edgesById;  // edge id -> Edge
    std::vector<std::vector<int>> adj;        // node id -> list of edge ids leaving it

    void resizeNodes(int n) {
        nodes.resize(n);
        adj.assign(n, {});
    }

    void addNode(Node n) {
        if ((int)nodes.size() <= n.id) {
            nodes.resize(n.id + 1);
            adj.resize(n.id + 1);
        }
        nodes[n.id] = std::move(n);
    }

    void addDirectedEdge(Edge e) {
        edgesById[e.id] = e;
        adj[e.u].push_back(e.id);
    }

    // ---- Dynamic update operations (Phase 1 "events") ----

    // Returns true if the edge existed and was active (now disabled).
    bool removeEdge(int edgeId) {
        auto it = edgesById.find(edgeId);
        if (it == edgesById.end()) return false;
        if (it->second.removed) return false; // already removed -> done:false
        it->second.removed = true;
        return true;
    }

    // Patch fields: length, average_time, speed_profile, road_type.
    // If edge is currently removed, this call also reopens it (per spec).
    // If patch empty and edge not removed -> "ignore" (done:false) per spec;
    // if patch empty and edge removed -> restore using previously stored values.
    struct EdgePatch {
        std::optional<double> length;
        std::optional<double> average_time;
        std::optional<std::vector<double>> speed_profile;
        std::optional<RoadType> road_type;
        bool empty() const {
            return !length && !average_time && !speed_profile && !road_type;
        }
    };

    bool modifyEdge(int edgeId, const EdgePatch& patch) {
        auto it = edgesById.find(edgeId);
        if (it == edgesById.end()) return false;
        Edge& e = it->second;

        if (e.removed) {
            // Reopen; apply patch fields if present, else keep old stored values.
            if (patch.length) e.length = *patch.length;
            if (patch.average_time) e.average_time = *patch.average_time;
            if (patch.speed_profile) e.speed_profile = *patch.speed_profile;
            if (patch.road_type) e.road_type = *patch.road_type;
            e.removed = false;
            return true;
        }

        if (patch.empty()) return false; // edge active, empty patch -> ignore

        if (patch.length) e.length = *patch.length;
        if (patch.average_time) e.average_time = *patch.average_time;
        if (patch.speed_profile) e.speed_profile = *patch.speed_profile;
        if (patch.road_type) e.road_type = *patch.road_type;
        return true;
    }

    // ---- Time-dependent traversal helper ----
    // 96 slots of 15 minutes each, covering a day. `tSeconds` is elapsed time
    // since t=0 (start of query), per spec: "assume you are at the starting
    // node at t=0" and slots advance every 15 min of *elapsed* time.
    static double speedAtElapsed(const Edge& e, double tSeconds) {
        if (!e.hasSpeedProfile()) {
            // derive an effective speed from average_time & length as fallback
            if (e.average_time <= 0) return 1e-6;
            return e.length / e.average_time;
        }
        int slot = static_cast<int>(tSeconds / 900.0); // 900s = 15 min
        if (slot < 0) slot = 0;
        if (slot >= (int)e.speed_profile.size()) slot = (int)e.speed_profile.size() - 1;
        return e.speed_profile[slot];
    }

    static double euclidean(const Node& a, const Node& b) {
        double dx = a.lat - b.lat, dy = a.lon - b.lon;
        return std::sqrt(dx * dx + dy * dy);
    }
};
