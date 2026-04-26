#include "Airport.h"
#include <iostream>
#include <vector>

using namespace std;

int main() {
    Graph g;

    g.loadFromCSV("airports.txt");

    int choice;

    do {
        cout << "\n1. Shortest path (least distance)";
        cout << "\n2. Cheapest path (lowest cost)";
        cout << "\n3. Shortest paths to state";
        cout << "\n4. Path with stops";
        cout << "\n5. Count connections";
        cout << "\n6. Prim MST";
        cout << "\n7. Kruskal MST";
        cout << "\n8. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "Invalid input. Enter a number from 1 to 8.\n";
            continue;
        }

        if (choice == 1) {
            string a, b;

            cout << "Origin: ";
            cin >> a;

            cout << "Destination: ";
            cin >> b;

            g.printPath(g.shortestPath(a, b, true));
        }
        else if (choice == 2) {
            string a, b;

            cout << "Origin: ";
            cin >> a;

            cout << "Destination: ";
            cin >> b;

            g.printPath(g.shortestPath(a, b, false));
        }
        else if (choice == 3) {
            string origin;
            string state;

            cout << "Origin: ";
            cin >> origin;

            cout << "Destination state abbreviation: ";
            cin >> state;

            vector<PathResult> results = g.shortestPathsToState(origin, state, true);

            for (const auto& result : results) {
                g.printPath(result);
                cout << endl;
            }
        }
        else if (choice == 4) {
            string a, b;
            int stops;

            cout << "Origin: ";
            cin >> a;

            cout << "Destination: ";
            cin >> b;

            cout << "Max stops: ";
            cin >> stops;

            g.printPath(g.shortestPathWithStops(a, b, stops, true));
        }
        else if (choice == 5) {
            g.countConnections();
        }
        else if (choice == 6) {
            Graph g2 = g.makeUndirectedGraph();
            g2.primMST();
        }
        else if (choice == 7) {
            Graph g2 = g.makeUndirectedGraph();
            g2.kruskalMST();
        }

    } while (choice != 8);

    return 0;
}