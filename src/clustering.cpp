#include "clustering.hpp"

#include <limits>
#include <thread>
#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------------------
// Helper: build the initial N×N distance matrix.
// dist[i][j] = Euclidean distance between point i and point j.
// dist[i][i] = infinity (a point is never its own nearest neighbour).
// ---------------------------------------------------------------------------
static std::vector<std::vector<double>> build_distance_matrix(
    const std::vector<Point>& points)
{
    const int n = static_cast<int>(points.size());
    const double INF = std::numeric_limits<double>::infinity();

    std::vector<std::vector<double>> dist(n, std::vector<double>(n, INF));

    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            double d = euclidean_distance(points[i], points[j]);
            dist[i][j] = d;
            dist[j][i] = d;
        }
    }
    return dist;
}

// ===========================================================================
//  Sequential agglomerative single-linkage clustering
// ===========================================================================
std::vector<MergeStep> hierarchical_clustering_sequential(
    const std::vector<Point>& points)
{
    const int n = static_cast<int>(points.size());
    const double INF = std::numeric_limits<double>::infinity();

    // Build the full pairwise distance matrix.
    auto dist = build_distance_matrix(points);

    // Track which clusters are still active.
    std::vector<bool> active(n, true);
    int num_active = n;

    std::vector<MergeStep> history;
    history.reserve(n - 1);

    // We perform exactly n-1 merges.
    while (num_active > 1) {

        // --- Step 1: find the closest pair among active clusters (i < j). ---
        double best_dist = INF;
        int best_i = -1, best_j = -1;

        for (int i = 0; i < n; ++i) {
            if (!active[i]) continue;
            for (int j = i + 1; j < n; ++j) {
                if (!active[j]) continue;
                if (dist[i][j] < best_dist) {
                    best_dist = dist[i][j];
                    best_i = i;
                    best_j = j;
                }
            }
        }

        // --- Step 2: merge cluster best_j into cluster best_i. ---
        active[best_j] = false;
        --num_active;

        // --- Step 3: update distances using single-linkage rule. ---
        // For every other active cluster k, the new distance to the merged
        // cluster is the minimum of its old distances to best_i and best_j.
        for (int k = 0; k < n; ++k) {
            if (!active[k] || k == best_i) continue;
            double new_d = std::min(dist[best_i][k], dist[best_j][k]);
            dist[best_i][k] = new_d;
            dist[k][best_i] = new_d;

            // Invalidate the row/column of the absorbed cluster.
            dist[best_j][k] = INF;
            dist[k][best_j] = INF;
        }

        history.push_back({best_i, best_j, best_dist, num_active});
    }

    return history;
}

// ===========================================================================
//  Parallel agglomerative single-linkage clustering
// ===========================================================================
std::vector<MergeStep> hierarchical_clustering_parallel(
    const std::vector<Point>& points,
    int num_threads)
{
    const int n = static_cast<int>(points.size());
    const double INF = std::numeric_limits<double>::infinity();

    auto dist = build_distance_matrix(points);

    std::vector<bool> active(n, true);
    int num_active = n;

    std::vector<MergeStep> history;
    history.reserve(n - 1);

    // Each thread writes its local best into a separate slot (no data race).
    std::vector<BestPair> local_bests(num_threads);

    while (num_active > 1) {

        // --- Parallel closest-pair search ---
        // Partition the row indices [0, n) among threads.
        // Each thread scans its assigned rows for the minimum active pair.

        auto search_task = [&](int thread_id) {
            int rows_per_thread = (n + num_threads - 1) / num_threads;
            int row_start = thread_id * rows_per_thread;
            int row_end   = std::min(row_start + rows_per_thread, n);

            double best_d = INF;
            int bi = -1, bj = -1;

            for (int i = row_start; i < row_end; ++i) {
                if (!active[i]) continue;
                for (int j = i + 1; j < n; ++j) {
                    if (!active[j]) continue;
                    if (dist[i][j] < best_d) {
                        best_d = dist[i][j];
                        bi = i;
                        bj = j;
                    }
                }
            }

            local_bests[thread_id] = {best_d, bi, bj};
        };

        // Launch threads.
        std::vector<std::thread> threads;
        threads.reserve(num_threads);
        for (int t = 0; t < num_threads; ++t) {
            threads.emplace_back(search_task, t);
        }
        for (auto& th : threads) {
            th.join();
        }

        // Reduce: pick the global minimum from the per-thread results.
        double best_dist = INF;
        int best_i = -1, best_j = -1;
        for (int t = 0; t < num_threads; ++t) {
            if (local_bests[t].distance < best_dist) {
                best_dist = local_bests[t].distance;
                best_i = local_bests[t].i;
                best_j = local_bests[t].j;
            }
        }

        // --- Merge (sequential) ---
        active[best_j] = false;
        --num_active;

        // --- Distance update (parallelised over k) ---
        auto update_task = [&](int thread_id) {
            int per_thread = (n + num_threads - 1) / num_threads;
            int k_start = thread_id * per_thread;
            int k_end   = std::min(k_start + per_thread, n);

            for (int k = k_start; k < k_end; ++k) {
                if (!active[k] || k == best_i) continue;
                double new_d = std::min(dist[best_i][k], dist[best_j][k]);
                dist[best_i][k] = new_d;
                dist[k][best_i] = new_d;
                dist[best_j][k] = INF;
                dist[k][best_j] = INF;
            }
        };

        threads.clear();
        for (int t = 0; t < num_threads; ++t) {
            threads.emplace_back(update_task, t);
        }
        for (auto& th : threads) {
            th.join();
        }

        history.push_back({best_i, best_j, best_dist, num_active});
    }

    return history;
}

// ===========================================================================
//  Correctness check: compare merge-distance sequences
// ===========================================================================
bool compare_merge_distances(
    const std::vector<MergeStep>& a,
    const std::vector<MergeStep>& b,
    double tolerance)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::fabs(a[i].distance - b[i].distance) > tolerance) {
            return false;
        }
    }
    return true;
}
