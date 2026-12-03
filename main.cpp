
#include <memory>

#include "baselines.hpp"
#include "elastic_ring.hpp"
#include "tsp_model.hpp"

int main(int argc, char** argv) {
    int n = argc > 1 ? std::stoi(argv[1]) : 40;
    uint64_t seed = argc > 2 ? std::stoull(argv[2]) : 42;

    Instance inst = Instance::random(n, seed);

    std::vector<std::unique_ptr<Solver>> solvers;
    solvers.push_back(std::make_unique<RandomSolver>(1));
    solvers.push_back(std::make_unique<NearestNeighborSolver>());
    solvers.push_back(std::make_unique<TwoOptSolver>());
    solvers.push_back(std::make_unique<ElasticRingSolver>());
    if (n <= 16) solvers.push_back(std::make_unique<HeldKarpSolver>());  // small n only

    std::vector<Solution> results;
    for (auto& s : solvers) {
        results.push_back(s->solve(inst));
        std::cout << results.back() << "\n";
    }

    const Solution& best = *std::min_element(
        results.begin(), results.end(),
        [](const Solution& a, const Solution& b) { return a.length < b.length; });
    inst.saveSvg("best_tour.svg", best.tour, "Best: " + best.solver);
    std::cout << "Wrote best_tour.svg\n";
    return 0;
}