#pragma once

#include <vector>
#include <string>
#include "point.hpp"

// A single row of benchmark results.
struct BenchmarkResult {
    int n;
    int dim;
    std::string version;   // "sequential" or "parallel"
    int num_threads;
    double time_seconds;
    double speedup;
};

// Run the full benchmark suite for a given set of dataset sizes, dimensions,
// and thread counts.  Returns all collected results.
std::vector<BenchmarkResult> run_benchmarks(
    const std::vector<int>& sizes,
    int dim,
    const std::vector<int>& thread_counts,
    unsigned int seed
);

// Write benchmark results to a CSV file.
void write_results_csv(
    const std::string& path,
    const std::vector<BenchmarkResult>& results
);

// Print benchmark results to stdout in a human-readable table.
void print_results(const std::vector<BenchmarkResult>& results);
