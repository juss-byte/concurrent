# Parallel Hierarchical Clustering — CSE305 Project

## Overview

This project implements **agglomerative hierarchical clustering** using
**single-linkage** and **Euclidean distance**, then compares a sequential
implementation against a parallel CPU version built with `std::thread`.

## What is Hierarchical Clustering?

Hierarchical clustering builds a tree (dendrogram) of nested clusters.  In the
**agglomerative** (bottom-up) variant every data point starts as its own
cluster, and the two closest clusters are repeatedly merged until only one
remains.

**Linkage** defines the distance between two clusters.  With *single-linkage*
the inter-cluster distance is the **minimum** distance between any pair of
points, one from each cluster.

## Chosen Configuration

| Parameter       | Value                          |
|-----------------|--------------------------------|
| Metric          | Euclidean distance             |
| Linkage         | Single-linkage (min distance)  |
| Parallelisation | CPU multithreading (`std::thread`) |

## Algorithm

### Sequential

1. Compute the full *N × N* pairwise distance matrix.
2. Repeat *N − 1* times:
   a. Scan the matrix for the closest pair of active clusters.
   b. Merge the two clusters (deactivate one).
   c. Update distances with the single-linkage rule:
      `d(merged, k) = min(d(i, k), d(j, k))`.

### Parallel

The algorithm is identical, but **step 2a** (closest-pair search) and
**step 2c** (distance update) are divided among multiple threads:

* Each thread scans a disjoint range of matrix rows and writes its local best
  pair into a private slot — no synchronisation needed during the scan.
* After all threads join, the main thread reduces the per-thread results to
  find the global minimum.
* The merge decision itself is sequential (one merge per iteration).

### Complexity

The naïve implementation has **O(n³)** time complexity: *O(n)* merge
iterations, each scanning *O(n²)* candidate pairs.  The parallel version
reduces the wall-clock time of the scan proportionally to the number of
threads, but the total work stays the same.

## Project Structure

```
project/
  CMakeLists.txt
  README.md
  src/
    main.cpp          – entry point, correctness test + benchmarks
    point.hpp         – Point struct, Euclidean distance, RNG
    clustering.hpp    – MergeStep / BestPair structs, function declarations
    clustering.cpp    – sequential & parallel clustering implementations
    benchmark.hpp     – BenchmarkResult struct, runner / CSV / printing
    benchmark.cpp     – benchmark implementation
  data/               – (empty, for optional real datasets)
  results/            – benchmark_results.csv is written here
```

## How to Compile

```bash
cd project
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Requires a C++17-capable compiler (GCC ≥ 7, Clang ≥ 5, MSVC ≥ 19.14).

No external dependencies — only the C++ standard library and pthreads.

## How to Run

```bash
./build/clustering_project
```

The program will:

1. Run a small correctness test (n = 10) comparing sequential and parallel
   output.
2. Benchmark both versions for n = 100, 300, 500, 1000 with 2, 4, and 8
   threads.
3. Print a summary table.
4. Save detailed results to `results/benchmark_results.csv`.

## Output

Example console output:

```
Dataset n = 500, dim = 2
Sequential: 1.2300 s
Parallel 2 threads: 0.7800 s, speedup 1.58
Parallel 4 threads: 0.5100 s, speedup 2.41
Parallel 8 threads: 0.4900 s, speedup 2.51
```

The CSV file has columns: `n,dim,version,num_threads,time_seconds,speedup`.

## Limitations

* **O(n³) complexity** — datasets much larger than ~2000 points become
  impractical with this naïve approach.
* **Thread-creation overhead** — for very small *n* the parallel version can be
  slower than sequential because threads are spawned at every merge iteration.
* **Load imbalance** — rows are distributed evenly by index, but later
  iterations have many inactive rows, so some threads may get less useful work
  than others.
* **Single-linkage only** — complete-linkage or average-linkage would need
  different update rules but the parallelisation strategy would be similar.
