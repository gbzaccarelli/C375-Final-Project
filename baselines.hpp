//Just References
#pragma once

#include "tsp_model.hpp"

class RandomSolver : public Solver {
public:
    explicit RandomSolver(uint64_t seed = 1) : Solver("Random"), rng_(seed) {}

protected:
    Tour solveImpl(const Instance& inst, std::vector<double>&) override {
        return inst.randomTour(rng_);
    }

private:
    std::mt19937_64 rng_;
};

class NearestNeighborSolver : public Solver {
public:
    explicit NearestNeighborSolver(int start = 0) : Solver("NearestNeighbor"), start_(start) {}

    // Exposed so other solvers can reuse it as a starting tour.
    Tour construct(const Instance& inst) const {
        std::vector<char> visited(inst.n, 0);
        Tour tour{start_};
        visited[start_] = 1;
        for (int k = 1; k < inst.n; ++k) {
            int cur = tour.back(), best = -1;
            for (int c = 0; c < inst.n; ++c)
                if (!visited[c] && (best < 0 || inst.dist(cur, c) < inst.dist(cur, best))) best = c;
            tour.push_back(best);
            visited[best] = 1;
        }
        return tour;
    }

protected:
    Tour solveImpl(const Instance& inst, std::vector<double>&) override { return construct(inst); }

private:
    int start_;
};

class TwoOptSolver : public Solver {
public:
    TwoOptSolver() : Solver("2-opt") {}

protected:
    Tour solveImpl(const Instance& inst, std::vector<double>& history) override {
        Tour tour = NearestNeighborSolver().construct(inst);
        double len = inst.tourLength(tour);
        history.push_back(len);
        bool improved = true;
        while (improved) {
            improved = false;
            for (int i = 0; i < inst.n - 1; ++i)
                for (int j = i + 1; j < inst.n; ++j) {
                    double d = inst.twoOptDelta(tour, i, j);
                    if (d < -1e-9) {
                        Instance::twoOptMove(tour, i, j);
                        len += d;
                        history.push_back(len);
                        improved = true;
                    }
                }
        }
        return tour;
    }
};

class HeldKarpSolver : public Solver {
public:
    HeldKarpSolver() : Solver("HeldKarp(exact)") {}

protected:
    Tour solveImpl(const Instance& inst, std::vector<double>&) override {
        const int n = inst.n;
        if (n > 20) throw std::runtime_error("HeldKarpSolver supports at most 20 cities");
        Tour result(n);
        std::iota(result.begin(), result.end(), 0);
        if (n <= 3) return result;

        // City 0 is the fixed start
        const int m = n - 1;
        const size_t full = (size_t(1) << m) - 1;
        const double INF = 1e300;
        std::vector<double> dp((full + 1) * m, INF);
        std::vector<int8_t> parent((full + 1) * m, -1);
        auto at = [m](size_t mask, int j) { return mask * m + j; };

        for (int j = 0; j < m; ++j) dp[at(size_t(1) << j, j)] = inst.dist(0, j + 1);
        for (size_t mask = 1; mask <= full; ++mask)
            for (int j = 0; j < m; ++j) {
                if (!(mask >> j & 1) || dp[at(mask, j)] >= INF) continue;
                for (int k = 0; k < m; ++k) {
                    if (mask >> k & 1) continue;
                    size_t nm = mask | (size_t(1) << k);
                    double cand = dp[at(mask, j)] + inst.dist(j + 1, k + 1);
                    if (cand < dp[at(nm, k)]) {
                        dp[at(nm, k)] = cand;
                        parent[at(nm, k)] = static_cast<int8_t>(j);
                    }
                }
            }

        int last = 0;
        double best = INF;
        for (int j = 0; j < m; ++j) {
            double c = dp[at(full, j)] + inst.dist(j + 1, 0);
            if (c < best) { best = c; last = j; }
        }
        size_t mask = full;
        for (int pos = n - 1; pos >= 1; --pos) {
            result[pos] = last + 1;
            int p = parent[at(mask, last)];
            mask &= ~(size_t(1) << last);
            last = p;
        }
        result[0] = 0;
        return result;
    }
};