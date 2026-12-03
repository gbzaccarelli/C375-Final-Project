//Claude made this one
#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using Tour = std::vector<int>;  // permutation of 0..n-1; the return to start is implicit

// --------------------------------------------------------------------------- //
// Problem model
// --------------------------------------------------------------------------- //
struct Point {
    double x, y;
};

class Instance {
public:
    std::string name = "tsp";
    int n = 0;
    std::vector<Point> coords;  // may be empty if built from a raw matrix

    // ---- constructors --------------------------------------------------- //
    static Instance fromCoords(const std::vector<Point>& pts, const std::string& name = "tsp") {
        Instance inst;
        inst.name = name;
        inst.n = static_cast<int>(pts.size());
        inst.coords = pts;
        inst.dist_.assign(static_cast<size_t>(inst.n) * inst.n, 0.0);
        for (int i = 0; i < inst.n; ++i)
            for (int j = 0; j < inst.n; ++j)
                inst.dist_[idx(inst.n, i, j)] =
                    std::hypot(pts[i].x - pts[j].x, pts[i].y - pts[j].y);
        return inst;
    }

    // Build from your own (possibly asymmetric) n x n matrix, row-major.
    static Instance fromMatrix(int n, const std::vector<double>& matrix,
                               const std::string& name = "tsp") {
        if (matrix.size() != static_cast<size_t>(n) * n)
            throw std::invalid_argument("matrix must have n*n entries");
        Instance inst;
        inst.name = name;
        inst.n = n;
        inst.dist_ = matrix;
        return inst;
    }

    // Random Euclidean instance with n cities in a size x size square.
    static Instance random(int n, uint64_t seed = 42, double size = 100.0) {
        std::mt19937_64 rng(seed);
        std::uniform_real_distribution<double> u(0.0, size);
        std::vector<Point> pts(n);
        for (auto& p : pts) p = {u(rng), u(rng)};
        return fromCoords(pts, "random" + std::to_string(n));
    }

    // Text file with one "x y" pair per line (blank lines and '#' lines ignored).
    static Instance fromFile(const std::string& path) {
        std::ifstream in(path);
        if (!in) throw std::runtime_error("cannot open " + path);
        std::vector<Point> pts;
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ss(line);
            std::vector<double> vals;
            double v;
            while (ss >> v) vals.push_back(v);
            if (vals.size() >= 2) pts.push_back({vals[vals.size() - 2], vals.back()});
        }
        return fromCoords(pts, path);
    }

    // ---- data access ---------------------------------------------------- //
    double dist(int i, int j) const { return dist_[idx(n, i, j)]; }

    // ---- evaluation ----------------------------------------------------- //
    // Total length of the closed tour (includes the edge back to the start).
    double tourLength(const Tour& t) const {
        double total = 0.0;
        for (size_t i = 0; i < t.size(); ++i) total += dist(t[i], t[(i + 1) % t.size()]);
        return total;
    }

    // True if the tour visits every city exactly once.
    bool isValid(const Tour& t) const {
        if (static_cast<int>(t.size()) != n) return false;
        std::vector<char> seen(n, 0);
        for (int c : t) {
            if (c < 0 || c >= n || seen[c]) return false;
            seen[c] = 1;
        }
        return true;
    }

    void check(const Tour& t) const {
        if (!isValid(t)) throw std::runtime_error("Invalid tour: must visit each city exactly once");
    }

    // ---- move helpers for local search / metaheuristics ----------------- //
    // Change in length if the segment t[i+1..j] is reversed (symmetric TSP).
    // Negative means improvement. Requires 0 <= i < j < n.
    double twoOptDelta(const Tour& t, int i, int j) const {
        int a = t[i], b = t[(i + 1) % n];
        int c = t[j], e = t[(j + 1) % n];
        return dist(a, c) + dist(b, e) - dist(a, b) - dist(c, e);
    }

    // Reverse the segment t[i+1..j] in place.
    static void twoOptMove(Tour& t, int i, int j) {
        std::reverse(t.begin() + i + 1, t.begin() + j + 1);
    }

    Tour randomTour(std::mt19937_64& rng) const {
        Tour t(n);
        std::iota(t.begin(), t.end(), 0);
        std::shuffle(t.begin(), t.end(), rng);
        return t;
    }

    // ---- visualisation -------------------------------------------------- //
    // Writes an SVG image of the cities and (optionally) a tour. No libraries needed.
    void saveSvg(const std::string& path, const Tour& t = {}, const std::string& title = "") const {
        if (coords.empty()) throw std::runtime_error("Instance has no coordinates to plot");
        const double W = 600, pad = 30;
        double minx = coords[0].x, maxx = minx, miny = coords[0].y, maxy = miny;
        for (const auto& p : coords) {
            minx = std::min(minx, p.x); maxx = std::max(maxx, p.x);
            miny = std::min(miny, p.y); maxy = std::max(maxy, p.y);
        }
        double scale = (W - 2 * pad) / std::max({maxx - minx, maxy - miny, 1e-9});
        auto X = [&](int i) { return pad + (coords[i].x - minx) * scale; };
        auto Y = [&](int i) { return W - pad - (coords[i].y - miny) * scale; };

        std::ofstream out(path);
        out << "<svg xmlns='http://www.w3.org/2000/svg' width='" << W << "' height='" << W
            << "' style='background:white'>\n";
        if (!t.empty()) {
            check(t);
            out << "<polygon fill='none' stroke='steelblue' stroke-width='1.5' points='";
            for (int c : t) out << X(c) << "," << Y(c) << " ";
            out << "'/>\n";
        }
        for (int i = 0; i < n; ++i)
            out << "<circle cx='" << X(i) << "' cy='" << Y(i) << "' r='3.5' fill='crimson'/>"
                << "<text x='" << X(i) + 5 << "' y='" << Y(i) - 5
                << "' font-size='9' fill='#333'>" << i << "</text>\n";
        std::string label = title.empty() ? name : title;
        if (!t.empty()) {
            std::ostringstream ss;
            ss << label << " (length " << std::fixed << std::setprecision(2) << tourLength(t) << ")";
            label = ss.str();
        }
        out << "<text x='" << pad << "' y='18' font-size='13'>" << label << "</text>\n</svg>\n";
    }

private:
    std::vector<double> dist_;  // flat n*n matrix
    static size_t idx(int n, int i, int j) { return static_cast<size_t>(i) * n + j; }
};

// --------------------------------------------------------------------------- //
// Solution + solver interface
// --------------------------------------------------------------------------- //
struct Solution {
    Tour tour;
    double length = 0.0;
    std::string solver;
    double runtime = 0.0;          // seconds
    std::vector<double> history;   // optional: best length over time
};

inline std::ostream& operator<<(std::ostream& os, const Solution& s) {
    return os << std::left << std::setw(16) << s.solver << " length=" << std::fixed
              << std::setprecision(2) << s.length << "  time=" << std::setprecision(4)
              << s.runtime << "s";
}

// Subclass this and implement solveImpl. solve() handles timing and validation.
class Solver {
public:
    explicit Solver(std::string name) : name_(std::move(name)) {}
    virtual ~Solver() = default;

    Solution solve(const Instance& inst) {
        auto start = std::chrono::steady_clock::now();
        std::vector<double> history;
        Tour tour = solveImpl(inst, history);
        std::chrono::duration<double> dt = std::chrono::steady_clock::now() - start;
        inst.check(tour);  // catches bugs in your algorithm
        return {tour, inst.tourLength(tour), name_, dt.count(), history};
    }

protected:
    // Return a tour; optionally push best-length-so-far values into `history`.
    virtual Tour solveImpl(const Instance& inst, std::vector<double>& history) = 0;

private:
    std::string name_;
};