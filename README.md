# Graph-Based Routing System Simulation — CS293

## Setup

1. Download `json.hpp` from https://github.com/nlohmann/json/releases (single-header release)
   and place a copy in `Phase-1/third_party/json.hpp`, `Phase-2/third_party/json.hpp`,
   and `Phase-3/third_party/json.hpp` (or symlink Phase-2/3 to Phase-1's copy).
2. `make` builds all three binaries (`phase1`, `phase2`, `phase3`) in the repo root.
3. Run: `./phase1 graph.json queries.json output.json`

## Status / Roadmap

- [x] Repo + build skeleton, shared `Graph` model
- [x] Phase 1: dynamic updates (`remove_edge`, `modify_edge`)
- [x] Phase 1: `shortest_path` (distance + time-dependent, with node/road-type constraints)
- [x] Phase 1: `knn` (euclidean done; shortest_path-metric done via single-source Dijkstra)
- [ ] Phase 1: benchmarking script + test case generator (`scripts/`)
- [ ] Phase 2: `k_shortest_paths` (Yen's algorithm, simple paths, k up to 20)
- [ ] Phase 2: `k_shortest_paths_heuristic` (diversity + overlap-penalty aware)
- [ ] Phase 2: `approx_shortest_path` (needs 10-20x speedup over exact Dijkstra; consider
      landmarks/ALT, contraction hierarchies, or a precomputed sketch + refinement)
- [ ] Phase 3: pickup-delivery scheduling heuristic (min total time vs. min max time)
- [ ] Phase 3: extra research ideas (cancellations, prep time, order priority, etc.)
- [ ] Report.pdf (directory structure, Makefile explanation, assumptions, complexity,
      test case analysis, AI interaction log per course policy)

## Assumptions made so far (carry these into Report.pdf)

- Two-way edges from `graph.json` are expanded internally into two directed `Edge`
  entries; the reverse direction is given a synthetic id `-original_id` (the spec
  doesn't require the reverse edge to share the same id, only that inputs be simple
  per node pair).
- Time-dependent shortest path treats travel time as always non-negative and speeds
  as always positive, and runs Dijkstra directly on time-as-weight where the weight of
  an edge is evaluated using the elapsed time *at arrival* to its tail node. This is a
  standard time-dependent shortest path (TDSP) result but technically assumes a FIFO
  property (never beneficial to wait). Worth flagging explicitly in the report as an
  assumption, since 15-min discretized profiles could in principle violate strict FIFO.
- `KNN` with `metric: shortest_path` interprets "path from the nearest node to the
  query point" as: find the single nearest graph node (by raw euclidean distance) to
  the given lat/lon, then rank POI nodes of the given type by shortest-path *distance*
  (not time) from that node.

## Git workflow

This repo is initialized locally. To push it to GitHub:

```bash
git remote add origin https://github.com/<your-username>/<repo-name>.git
git branch -M main
git push -u origin main
```

Suggested working style for a team project:
- One branch per phase (`phase1`, `phase2`, `phase3`), merged into `main` via PRs once
  a query type passes your own test cases.
- Commit test-case *generator scripts* under `scripts/`, never the large generated
  JSON files themselves (per spec) — add generated data folders to `.gitignore`
  (already set up to ignore `test_data/*.json` except a small `samples/` folder you
  can keep for quick manual testing).
- Keep an AI-interaction log (course policy requires this in the report) — e.g. a
  `docs/ai_log.md` where each team member appends a short note + link/transcript
  whenever they use an AI tool.
