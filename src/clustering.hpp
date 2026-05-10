#pragma once

#include <vector>
#include <string>
#include "point.hpp"

// One step in the agglomerative merge history.
struct MergeStep {
    int cluster_a;
    int cluster_b;
    double distance;
    int remaining_clusters;
};

// Used internally by the parallel version: each thread finds its local best pair.
struct BestPair {
    double distance;
    int i;
    int j;
};

// ---- Sequential version ----
// Agglomerative single-linkage clustering.
// Returns the full merge history (n-1 merges for n points).
std::vector<MergeStep> hierarchical_clustering_sequential(
    const std::vector<Point>& points
);

// ---- Parallel version ----
// Same algorithm, but the closest-pair search is split across num_threads threads.
std::vector<MergeStep> hierarchical_clustering_parallel(
    const std::vector<Point>& points,
    int num_threads
);

// ---- Correctness check ----
// Compare two merge histories by their merge distances.
// Returns true if all corresponding distances match within the given tolerance.
bool compare_merge_distances(
    const std::vector<MergeStep>& a,
    const std::vector<MergeStep>& b,
    double tolerance = 1e-9
);
