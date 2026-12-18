
#include <memory>

#include "baselines.hpp"
#include "elastic_ring.hpp"
#include "tsp_model.hpp"

int main(int argc, char** argv) {
    int n = argc > 1 ? std::stoi(argv[1]) : 40;
    uint64_t seed = argc > 2 ? std::stoull(argv[2]) : 42;

    Instance inst = Instance::random(n, seed);
    
    inst.saveBeamInput("input.txt", 150, 1, 5);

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

    
int timeLimit = 150;
int visitTime = 1;

for (const Solution& result : results) {
    if (result.solver == "ElasticRing") {

        // Find the starting location (0) in the tour.
        int startIndex = 0;
        for (int i = 0; i < n; i++) {
            if (result.tour[i] == 0) {
                startIndex = i;
                break;
            }
        }

        long long timeUsed = 0;
        long long distanceUsed = 0;
        int housesVisited = 0;
        int previous = 0;

	std::cout << "\nElastic Ring Results\n";
	std::cout << "--------------------\n";
	std::cout << "Locations: " << n << "\n";
	std::cout << "Time limit: " << timeLimit << "\n";
	std::cout << "Visit time: " << visitTime << "\n";
	std::cout << "Full tour distance: " << result.length << "\n";
	std::cout << "Houses in full tour: " << n - 1 << "\n";

	std::cout << "Route within time limit: 0";

        // Follow Elastic Ring's tour starting from location 0.
        for (int step = 1; step < n; step++) {
            int index = (startIndex + step) % n;
            int house = result.tour[index];

            // Same rounded travel-time rule as Beam Search.
            int distance = static_cast<int>(
                ceil(inst.dist(previous, house))
            );

            if (timeUsed + distance + visitTime > timeLimit)
                break;

            distanceUsed += distance;
            timeUsed += distance + visitTime;
            housesVisited++;
            previous = house;

	    std::cout << " -> " << house;
        }

	std::cout << "\nHouses visited within limit: "
             << housesVisited;
	std::cout << "\nDistance within limit: "
             << distanceUsed;
	std::cout << "\nTime used within limit: "
             << timeUsed;
	std::cout << "\nRuntime: "
             << result.runtime * 1000 << " ms\n";
    }
}


    const Solution& best = *std::min_element(
        results.begin(), results.end(),
        [](const Solution& a, const Solution& b) { return a.length < b.length; });
    inst.saveSvg("best_tour.svg", best.tour, "Best: " + best.solver);
    std::cout << "Wrote best_tour.svg\n";
    return 0;
}
