#ifndef AIRPORT_H
#define AIRPORT_H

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

// airport + states + list of edges
struct EdgePort {
    string airport;
    string state;
    vector<Edge> edges;
};

// shortest path result
struct PathResult {
    vector<string> path;
    double totalWeight;

    PathResult() : totalWeight(0.0) {}
};

// airport + total direct connections
struct AirportConnections {
    string airport;
    int connections;
};

// edge used for Kruskal MST
struct MSTEdge {
    string from;
    string to;
    double cost;
};

// keeps track of which airports belong to same group
class AirportGroups {
private:
    vector<int> parent;

public:
    AirportGroups(int n);
    int find(int x);
    void unite(int a, int b);
};

class Graph {
private:
    vector<EdgePort> adjList;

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
        const string& destinationState,
        bool useDistance = true);

    PathResult shortestPathWithStops(const string& origin,
                                     const string& destination,
                                     int maxStops,
                                     bool useDistance = true);

    void printPath(const PathResult& result);

    void countConnections();

    Graph makeUndirectedGraph();

    void primMST();
    void kruskalMST();
};

#endif