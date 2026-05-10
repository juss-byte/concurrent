#include "benchmark.hpp"
#include "clustering.hpp"

#include <chrono>
#include <iostream>
#include <fstream>
#include <iomanip>

// ---------------------------------------------------------------------------
//  Run benchmarks
// ---------------------------------------------------------------------------
std::vector<BenchmarkResult> run_benchmarks(
    const std::vector<int>& sizes,
    int dim,
    const std::vector<int>& thread_counts,
    unsigned int seed)
{
    std::vector<BenchmarkResult> results;

    for (int n : sizes) {
        std::cout << "\n=== Dataset n = " << n << ", dim = " << dim
                  << " ===" << std::endl;

        auto points = generate_random_points(n, dim, seed);

        // --- Sequential ---
        auto t0 = std::chrono::high_resolution_clock::now();
        auto seq_history = hierarchical_clustering_sequential(points);
        auto t1 = std::chrono::high_resolution_clock::now();

        double seq_time =
            std::chrono::duration<double>(t1 - t0).count();

        std::cout << "Sequential: " << std::fixed << std::setprecision(4)
                  << seq_time << " s" << std::endl;

        results.push_back({n, dim, "sequential", 1, seq_time, 1.0});

        // --- Parallel for each thread count ---
        for (int t : thread_counts) {
            auto p0 = std::chrono::high_resolution_clock::now();
            auto par_history = hierarchical_clustering_parallel(points, t);
            auto p1 = std::chrono::high_resolution_clock::now();

            double par_time =
                std::chrono::duration<double>(p1 - p0).count();
            double speedup = seq_time / par_time;

            // Quick correctness check against the sequential result.
            bool ok = compare_merge_distances(seq_history, par_history);

            std::cout << "Parallel " << t << " threads: "
                      << std::fixed << std::setprecision(4) << par_time
                      << " s, speedup " << std::setprecision(2) << speedup
                      << (ok ? "" : "  *** MISMATCH ***") << std::endl;

            results.push_back({n, dim, "parallel", t, par_time, speedup});
        }
    }

    return results;
}

// ---------------------------------------------------------------------------
//  Write CSV
// ---------------------------------------------------------------------------
void write_results_csv(
    const std::string& path,
    const std::vector<BenchmarkResult>& results)
{
    std::ofstream out(path);
    if (!out.is_open()) {
        std::cerr << "Error: cannot open " << path << " for writing.\n";
        return;
    }

    out << "n,dim,version,num_threads,time_seconds,speedup\n";
    for (const auto& r : results) {
        out << r.n << "," << r.dim << "," << r.version << ","
            << r.num_threads << "," << std::fixed << std::setprecision(6)
            << r.time_seconds << "," << std::setprecision(4) << r.speedup
            << "\n";
    }

    std::cout << "\nResults written to " << path << std::endl;
}

// ---------------------------------------------------------------------------
//  Pretty-print table
// ---------------------------------------------------------------------------
void print_results(const std::vector<BenchmarkResult>& results) {
    std::cout << "\n" << std::left
              << std::setw(8)  << "n"
              << std::setw(6)  << "dim"
              << std::setw(14) << "version"
              << std::setw(10) << "threads"
              << std::setw(14) << "time (s)"
              << std::setw(10) << "speedup"
              << "\n";
    std::cout << std::string(62, '-') << "\n";

    for (const auto& r : results) {
        std::cout << std::left
                  << std::setw(8)  << r.n
                  << std::setw(6)  << r.dim
                  << std::setw(14) << r.version
                  << std::setw(10) << r.num_threads
                  << std::setw(14) << std::fixed << std::setprecision(4)
                  << r.time_seconds
                  << std::setw(10) << std::setprecision(2) << r.speedup
                  << "\n";
    }
}
