// SampleDriver.cpp
//
// This file documents the I/O contract each phaseN executable must follow
// (see project spec, Appendix section 2 "About SampleDriver.cpp"). It is not
// compiled directly into the phase binaries -- Phase-1/main.cpp,
// Phase-2/main.cpp, and Phase-3/main.cpp each implement this same contract:
//
//   1. argv = { graph.json, queries.json, output.json }
//   2. Load graph.json fully before doing any preprocessing.
//   3. Preprocessing time is not graded (keep it under ~5 min regardless).
//   4. Read queries.json, and process events ONE AT A TIME, in order
//      (batching is penalized -- see spec).
//   5. For each event: start a chrono timer, wrap processing in try/catch so
//      one bad query can't crash the run, run the query, then append
//      "processing_time" (ms) to that query's JSON result object.
//   6. Preserve event order in the output "results" array.
//   7. Copy "meta" from the input queries file into the output file.
//
// See Phase-1/main.cpp for the fully worked example of this contract.
