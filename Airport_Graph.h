#ifndef AIRPORT_GRAPH_H
#define AIRPORT_GRAPH_H

#include <string>
#include <vector>

using namespace std;

// Edge = flight
struct Edge {
    string destination;
    double distance;
    double cost;

    Edge(const string& dest, double dist, double c)
        : destination(dest), distance(dist), cost(c) {}
};

// Pair for airport and edges
struct EdgePort {
    string airport;
    vector<Edge> edges;
};

// Path result structure
struct PathResult {
    vector<string> path;
    double totalWeight;

    PathResult() : totalWeight(0.0) {}
};

class Graph {
private:

    // adjacency list
    vector<EdgePort> adjList;

    // Dijkstra helper
    PathResult dijkstra(const string& start,
                        const string& end,
                        bool useDistance);

public:

    Graph();

    void loadFromCSV(const string& filename);

    void addEdge(const string& origin,
                 const string& destination,
                 double distance,
                 double cost);

    PathResult shortestPath(const string& origin,
                            const string& destination,
                            bool useDistance = true);

    vector<PathResult> shortestPathsToState(
        const string& origin,
        const vector<string>& destinationAirports,
        bool useDistance = true);

    PathResult shortestPathWithStops(const string& origin,
                                     const string& destination,
                                     int maxStops,
                                     bool useDistance = true);

    void printPath(const PathResult& result);
};

#endif