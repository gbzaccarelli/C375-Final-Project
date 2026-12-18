#include <chrono>
#include <iostream>
#include <fstream>
using namespace std;

const int MAX = 200;
const int MAX_BEAM = 20;

struct Route {
    int path[MAX];
    int count;
    long long time;
};

// Global arrays avoid putting large data on the stack.
int travel[MAX][MAX];
Route beam[MAX_BEAM];
Route nextBeam[MAX_BEAM];

bool visited(const Route& r, int house) {
    for (int i = 0; i < r.count; i++) {
        if (r.path[i] == house)
            return true;
    }
    return false;
}

// Keep only the beamWidth routes with the lowest time.
void addToBeam(const Route& candidate,
               int& nextCount, int beamWidth) {

    int pos = 0;

    while (pos < nextCount &&
           nextBeam[pos].time <= candidate.time) {
        pos++;
    }

    if (pos >= beamWidth)
        return;

    if (nextCount < beamWidth)
        nextCount++;

    for (int i = nextCount - 1; i > pos; i--) {
        nextBeam[i] = nextBeam[i - 1];
    }

    nextBeam[pos] = candidate;
}

int main() {
    ifstream file("input.txt");

    if (!file) {
        cout << "Cannot open input.txt\n";
        return 1;
    }

    int n, beamWidth;
    long long timeLimit, visitTime;

    file >> n;
    file >> timeLimit >> visitTime >> beamWidth;

    if (!file || n < 1 || n > MAX ||
        beamWidth < 1 || beamWidth > MAX_BEAM ||
        timeLimit < 0 || visitTime < 0) {
        cout << "Invalid input settings\n";
        return 1;
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (!(file >> travel[i][j]) || travel[i][j] < 0) {
                cout << "Invalid distance matrix\n";
                return 1;
            }
        }
    }

    file.close();

    auto start = chrono::steady_clock::now();
    
    // Start at location 0.
    beam[0].path[0] = 0;
    beam[0].count = 1;
    beam[0].time = 0;

    int beamCount = 1;
    Route best = beam[0];

    while (beamCount > 0) {
        int nextCount = 0;

        for (int i = 0; i < beamCount; i++) {
            const Route& current = beam[i];
            int last = current.path[current.count - 1];

            // Try visiting each unvisited house.
            for (int house = 1; house < n; house++) {

                if (visited(current, house))
                    continue;

                long long newTime =
                    current.time + travel[last][house] + visitTime;

                if (newTime > timeLimit)
                    continue;

                Route candidate = current;
                candidate.path[candidate.count] = house;
                candidate.count++;
                candidate.time = newTime;

                // Prefer more houses, then less time.
                if (candidate.count > best.count ||
                    (candidate.count == best.count &&
                     candidate.time < best.time)) {
                    best = candidate;
                }

                addToBeam(candidate, nextCount, beamWidth);
            }
        }

        // No more valid routes can be extended.
        if (nextCount == 0)
            break;

        // Continue searching with the selected routes.
        beamCount = nextCount;

        for (int i = 0; i < beamCount; i++) {
            beam[i] = nextBeam[i];
        }
    }

    long long totalDistance = 0;

    for (int i = 1; i < best.count; i++) {
      int from = best.path[i - 1];
      int to = best.path[i];

      totalDistance += travel[from][to];
    }

    auto end = chrono::steady_clock::now();

    chrono::duration<double, milli> elapsed = end - start;

    cout << "\nBeam Search Results\n";
    cout << "-------------------\n";
    cout << "Locations: " << n << "\n";
    cout << "Time limit: " << timeLimit << "\n";
    cout << "Beam width: " << beamWidth << "\n";

    cout << "Route: ";
    for (int i = 0; i < best.count; i++) {
        if (i > 0) cout << " -> ";
        cout << best.path[i];
    }

    cout << "\nHouses visited: " << best.count - 1;
    cout << "\nTotal time: " << best.time;
    cout << "\nTotal distance: " << totalDistance;
    cout << "\nRuntime: " << elapsed.count() << " ms";
    cout << "\n";

    return 0;
}
