#ifndef AIRPORT_GRAPH_H
#define AIRPORT_GRAPH_H

#include <string>
#include <vector>
#include <unordered_map>
#include <utility>

// Structure to represent an edge in the graph
struct Edge {
    std::string destination;
    double distance;
    double cost;

    Edge(const std::string& dest, double dist, double c)
        : destination(dest), distance(dist), cost(c) {}
};

// Structure to store path results
struct PathResult {
    std::vector<std::string> path;
    double totalWeight;

    PathResult() : totalWeight(0.0) {}
};

class Graph {
private:
    // Adjacency list representation
    std::unordered_map<std::string, std::vector<Edge>> adjList;

    // Helper function for Dijkstra's algorithm
    PathResult dijkstra(const std::string& start,
                        const std::string& end,
                        bool useDistance);

public:
    // Constructor
    Graph();

    // Load graph from CSV file
    void loadFromCSV(const std::string& filename);

    // Add edge manually ( For testing)
    void addEdge(const std::string& origin,
                 const std::string& destination,
                 double distance,
                 double cost);

    // Shortest path between two airports
    PathResult shortestPath(const std::string& origin,
                            const std::string& destination,
                            bool useDistance = true);

    // Shortest paths to all airports in a state
    std::vector<PathResult> shortestPathsToState(
        const std::string& origin,
        const std::vector<std::string>& destinationAirports,
        bool useDistance = true);

    // Shortest path with maximum number of stops
    PathResult shortestPathWithStops(const std::string& origin,
                                     const std::string& destination,
                                     int maxStops,
                                     bool useDistance = true);

    // Utility function to print a path
    void printPath(const PathResult& result);

    
};

#endif