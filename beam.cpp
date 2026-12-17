#include <iostream>
#include <fstream>
using namespace std;

const int MAX = 20;
const int MAX_ROUTES = MAX * MAX;

struct Route {
    int path[MAX];
    int count;
    int time;
};

// Check whether a house is already in the route
bool visited(Route r, int house) {
    for (int i = 0; i < r.count; i++) {
        if (r.path[i] == house) {
            return true;
        }
    }
    return false;
}

int main() {
    ifstream file("input.txt");

    if (!file) {
        cout << "Cannot open input.txt" << endl;
        return 1;
    }

    int n, limit, visitTime, width;
    int travel[MAX][MAX];
    file >> n;
    file >> limit >> visitTime >> width;

    if (n < 1 || n > MAX || width < 1 || width > MAX) {
        cout << "Invalid input size or beam width" << endl;
        return 1;
    }

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            file >> travel[i][j];
        }
    }
    file.close();

     // Start at location 0 (S)
    Route beam[MAX];
    int beamCount = 1;

    beam[0].path[0] = 0;
    beam[0].count = 1;
    beam[0].time = 0;

    Route best = beam[0];

    while (beamCount > 0) {
        Route next[MAX_ROUTES];
        int nextCount = 0;

        // Try extending each route in the beam
        for (int i = 0; i < beamCount; i++) {
            Route r = beam[i];
            int current = r.path[r.count - 1];

            // Try every house
            for (int house = 1; house < n; house++) {

                if (visited(r, house)) {
                    continue;
                }

                int newTime = r.time
                            + travel[current][house]
                            + visitTime;

                if (newTime > limit) {
                    continue;
                }

		
                // Create a longer route
                Route newRoute = r;
                newRoute.path[newRoute.count] = house;
                newRoute.count++;
                newRoute.time = newTime;

                next[nextCount] = newRoute;
                nextCount++;

                // Save the best route found
                if (newRoute.count > best.count ||
                    (newRoute.count == best.count &&
                     newRoute.time < best.time)) {
                    best = newRoute;
                }
            }
        }

	 if (nextCount == 0) {
            break;
        }

        // Sort candidates by time (simple selection sort)
        for (int i = 0; i < nextCount - 1; i++) {
            int smallest = i;

            for (int j = i + 1; j < nextCount; j++) {
                if (next[j].time < next[smallest].time) {
                    smallest = j;
                }
            }

            Route temp = next[i];
            next[i] = next[smallest];
            next[smallest] = temp;
        }

	// Keep at most 'width' routes
        beamCount = nextCount;
        if (beamCount > width) {
            beamCount = width;
        }

        for (int i = 0; i < beamCount; i++) {
            beam[i] = next[i];
        }
    }

     cout << "Route: ";
    for (int i = 0; i < best.count; i++) {
        if (best.path[i] == 0) {
            cout << "S ";
        } else {
            cout << char('A' + best.path[i] - 1) << " ";
        }
    }

    cout << "\nHouses visited: " << best.count - 1;
    cout << "\nTotal time: " << best.time << " minutes\n";

    return 0;
}
