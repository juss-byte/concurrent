#pragma once

#include <vector>
#include <cmath>
#include <random>
#include <stdexcept>

// A point in arbitrary-dimensional space.
struct Point {
    std::vector<double> coordinates;
};

// Euclidean distance between two points of the same dimension.
inline double euclidean_distance(const Point& a, const Point& b) {
    if (a.coordinates.size() != b.coordinates.size()) {
        throw std::invalid_argument("Points must have the same dimension");
    }
    double sum = 0.0;
    for (size_t d = 0; d < a.coordinates.size(); ++d) {
        double diff = a.coordinates[d] - b.coordinates[d];
        sum += diff * diff;
    }
    return std::sqrt(sum);
}

// Generate n random points in [0, 1]^dim using a fixed seed for reproducibility.
inline std::vector<Point> generate_random_points(int n, int dim, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(0.0, 1.0);

    std::vector<Point> points(n);
    for (int i = 0; i < n; ++i) {
        points[i].coordinates.resize(dim);
        for (int d = 0; d < dim; ++d) {
            points[i].coordinates[d] = dist(rng);
        }
    }
    return points;
}
