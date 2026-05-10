#include <iostream>
#include <vector>

#include "point.hpp"
#include "clustering.hpp"
#include "benchmark.hpp"

int main() {
    // ---------------------------------------------------------------
    //  1.  Small correctness test (n = 10)
    // ---------------------------------------------------------------
    {
        const int n = 10;
        const int dim = 2;
        const unsigned int seed = 42;

        std::cout << "--- Correctness test (n = " << n << ") ---\n";
        auto points = generate_random_points(n, dim, seed);

        auto seq = hierarchical_clustering_sequential(points);
        auto par = hierarchical_clustering_parallel(points, 4);

        bool ok = compare_merge_distances(seq, par);
        std::cout << "Sequential vs parallel (4 threads): "
                  << (ok ? "PASS" : "FAIL") << "\n";

        std::cout << "\nMerge history (sequential):\n";
        for (const auto& m : seq) {
            std::cout << "  merge(" << m.cluster_a << ", " << m.cluster_b
                      << ")  dist = " << m.distance
                      << "  remaining = " << m.remaining_clusters << "\n";
        }
        std::cout << std::endl;
    }

    // ---------------------------------------------------------------
    //  2.  Full benchmark suite
    // ---------------------------------------------------------------
    const std::vector<int> sizes = {100, 300, 500, 1000, 2000};
    const std::vector<int> thread_counts = {2, 4, 8, 16};
    const int dim = 2;
    const unsigned int seed = 123;

    auto results = run_benchmarks(sizes, dim, thread_counts, seed);

    // Pretty table.
    print_results(results);

    // Save to CSV.
    write_results_csv("results/benchmark_results.csv", results);

    return 0;
}
