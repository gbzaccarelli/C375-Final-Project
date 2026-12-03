
#pragma once

#include "tsp_model.hpp"

class ElasticRingSolver : public Solver {
public:
    explicit ElasticRingSolver(int restarts = 6, int epochs = 150, uint64_t seed = 7)
        : Solver("ElasticRing"), restarts_(restarts), epochs_(epochs), seed_(seed) {}

protected:
    Tour solveImpl(const Instance& inst, std::vector<double>& history) override {
        if (inst.coords.empty())
            throw std::runtime_error("ElasticRingSolver needs city coordinates");
        const int n = inst.n;
        Tour best(n);
        std::iota(best.begin(), best.end(), 0);
        if (n <= 3) return best;

        std::mt19937_64 rng(seed_);
        double bestLen = 1e300;
        for (int r = 0; r < restarts_; ++r) {
            Tour t = growRing(inst, rng);
            polish(inst, t);
            double len = inst.tourLength(t);
            if (len < bestLen - 1e-12) {
                bestLen = len;
                best = t;
            }
            history.push_back(bestLen);
        }
        return best;
    }

private:
    int restarts_, epochs_;
    uint64_t seed_;

    Tour growRing(const Instance& inst, std::mt19937_64& rng) const {
        const int n = inst.n;
        const int m = std::max(8, 4 * n);  // neurons on the ring

        double minx = inst.coords[0].x, maxx = minx, miny = inst.coords[0].y, maxy = miny;
        for (const auto& p : inst.coords) {
            minx = std::min(minx, p.x); maxx = std::max(maxx, p.x);
            miny = std::min(miny, p.y); maxy = std::max(maxy, p.y);
        }
        const double cx = (minx + maxx) / 2, cy = (miny + maxy) / 2;
        const double rad = 0.25 * std::max({maxx - minx, maxy - miny, 1e-9});
        const double twoPi = 6.283185307179586;

        std::vector<Point> ring(m);
        for (int k = 0; k < m; ++k)
            ring[k] = {cx + rad * std::cos(twoPi * k / m), cy + rad * std::sin(twoPi * k / m)};

        const double sigma0 = std::max(2.0, 0.1 * m), sigmaEnd = 0.7;
        const double alpha0 = 0.8, alphaEnd = 0.02;
        const long total = static_cast<long>(epochs_) * n;

        std::vector<int> order(n);
        std::iota(order.begin(), order.end(), 0);
        long step = 0;
        for (int e = 0; e < epochs_; ++e) {
            std::shuffle(order.begin(), order.end(), rng);
            for (int c : order) {
                double frac = static_cast<double>(step++) / total;
                double sigma = sigma0 * std::pow(sigmaEnd / sigma0, frac);
                double alpha = alpha0 * std::pow(alphaEnd / alpha0, frac);

                const Point& city = inst.coords[c];
                int win = nearestNeuron(ring, city);

                int w = std::min(m / 2, static_cast<int>(std::ceil(3 * sigma)));
                for (int off = -w; off <= w; ++off) {
                    int j = ((win + off) % m + m) % m;
                    double g = alpha * std::exp(-(double)off * off / (2 * sigma * sigma));
                    ring[j].x += g * (city.x - ring[j].x);
                    ring[j].y += g * (city.y - ring[j].y);
                }
            }
        }

        std::vector<int> pos(n);
        std::vector<double> gap(n);
        for (int c = 0; c < n; ++c) {
            pos[c] = nearestNeuron(ring, inst.coords[c]);
            double dx = inst.coords[c].x - ring[pos[c]].x, dy = inst.coords[c].y - ring[pos[c]].y;
            gap[c] = dx * dx + dy * dy;
        }
        Tour tour(n);
        std::iota(tour.begin(), tour.end(), 0);
        std::sort(tour.begin(), tour.end(), [&](int a, int b) {
            return pos[a] != pos[b] ? pos[a] < pos[b] : gap[a] < gap[b];
        });
        return tour;
    }

    static int nearestNeuron(const std::vector<Point>& ring, const Point& p) {
        int best = 0;
        double bd = 1e300;
        for (int k = 0; k < static_cast<int>(ring.size()); ++k) {
            double dx = p.x - ring[k].x, dy = p.y - ring[k].y, d = dx * dx + dy * dy;
            if (d < bd) { bd = d; best = k; }
        }
        return best;
    }

    static void polish(const Instance& inst, Tour& t) {
        bool improved = true;
        while (improved) {
            improved = false;
            for (int i = 0; i < inst.n - 1; ++i)
                for (int j = i + 1; j < inst.n; ++j)
                    if (inst.twoOptDelta(t, i, j) < -1e-9) {
                        Instance::twoOptMove(t, i, j);
                        improved = true;
                    }
            if (orOptPass(inst, t)) improved = true;
        }
    }

    static bool orOptPass(const Instance& inst, Tour& t) {
        const int n = inst.n;
        bool any = false;
        for (int L = 1; L <= 3 && L < n - 2; ++L) {
            for (int i = 0; i + L <= n; ++i) {
                const int prev = t[(i - 1 + n) % n], next = t[(i + L) % n];
                const int s0 = t[i], s1 = t[i + L - 1];
                const double removeGain =
                    inst.dist(prev, s0) + inst.dist(s1, next) - inst.dist(prev, next);

                Tour rest;
                rest.reserve(n - L);
                for (int k = 0; k < n; ++k)
                    if (k < i || k >= i + L) rest.push_back(t[k]);
                const int sz = static_cast<int>(rest.size());

                double bestDelta = -1e-9;
                int bestK = -1;
                bool bestRev = false;
                for (int k = 0; k < sz; ++k) {
                    int a = rest[k], b = rest[(k + 1) % sz];
                    double base = inst.dist(a, b);
                    double fwd = inst.dist(a, s0) + inst.dist(s1, b) - base;
                    double rev = inst.dist(a, s1) + inst.dist(s0, b) - base;
                    double delta = std::min(fwd, rev) - removeGain;
                    if (delta < bestDelta) {
                        bestDelta = delta;
                        bestK = k;
                        bestRev = rev < fwd;
                    }
                }
                if (bestK >= 0) {
                    Tour seg(t.begin() + i, t.begin() + i + L);
                    if (bestRev) std::reverse(seg.begin(), seg.end());
                    Tour nt;
                    nt.reserve(n);
                    for (int k = 0; k <= bestK; ++k) nt.push_back(rest[k]);
                    nt.insert(nt.end(), seg.begin(), seg.end());
                    for (int k = bestK + 1; k < sz; ++k) nt.push_back(rest[k]);
                    t = std::move(nt);
                    any = true;
                }
            }
        }
        return any;
    }
};