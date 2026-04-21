#include "Airport_Graph.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <queue>
#include <limits>
#include <algorithm>

Graph::Graph() {}

// Add edge to graph
void Graph::addEdge(const std::string& origin,
                    const std::string& destination,
                    double distance,
                    double cost) {
    adjList[origin].push_back(Edge(destination, distance, cost));
}

// Load CSV file
void Graph::loadFromCSV(const std::string& filename) {
    std::ifstream file(filename);
    std::string line;

    if (!file.is_open()) {
        std::cerr << "Error: Could not open file.\n";
        return;
    }

    
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string origin, destination;
        double distance, cost;
        std::string temp, origin_city, destination_city;

        getline(ss, origin, ',');
        getline(ss, destination, ',');
        getline(ss, origin_city, ',');
        getline(ss, destination_city, ',');
        getline(ss, temp, ',');
        distance = std::stod(temp);
        getline(ss, temp, ',');
        cost = std::stod(temp);

        addEdge(origin, destination, distance, cost);
    }

    file.close();
}

// Dijkstra’s algorithm
PathResult Graph::dijkstra(const std::string& start,
                           const std::string& end,
                           bool useDistance) {

    std::unordered_map<std::string, double> dist;
    std::unordered_map<std::string, std::string> prev;

    // Min heap: (distance, node)
    auto cmp = [](const std::pair<double, std::string>& a,
                  const std::pair<double, std::string>& b) {
        return a.first > b.first;
    };

    std::priority_queue<
        std::pair<double, std::string>,
        std::vector<std::pair<double, std::string>>,
        decltype(cmp)> pq(cmp);

    for (auto& pair : adjList) {
        dist[pair.first] = std::numeric_limits<double>::infinity();
    }

    dist[start] = 0;
    pq.push({0, start});

    while (!pq.empty()) {
        auto [currentDist, current] = pq.top();
        pq.pop();

        if (current == end) break;

        for (const Edge& edge : adjList[current]) {
            double weight = useDistance ? edge.distance : edge.cost;
            double newDist = currentDist + weight;

            if (newDist < dist[edge.destination]) {
                dist[edge.destination] = newDist;
                prev[edge.destination] = current;
                pq.push({newDist, edge.destination});
            }
        }
    }

    PathResult result;

    if (dist[end] == std::numeric_limits<double>::infinity()) {
        std::cout << "No path exists.\n";
        return result;
    }

    // Reconstruct path
    std::string current = end;
    while (current != start) {
        result.path.push_back(current);
        current = prev[current];
    }
    result.path.push_back(start);
    std::reverse(result.path.begin(), result.path.end());

    result.totalWeight = dist[end];
    return result;
}

// Shortest path between two airports
PathResult Graph::shortestPath(const std::string& origin,
                               const std::string& destination,
                               bool useDistance) {

    PathResult result = dijkstra(origin, destination, useDistance);

    if (result.path.empty()) {
        std::cout << "No path found from " << origin
                  << " to " << destination << ".\n";
    }

    return result;
}

// Shortest paths to all airports in a state
std::vector<PathResult> Graph::shortestPathsToState(
    const std::string& origin,
    const std::vector<std::string>& destinationAirports,
    bool useDistance) {

    std::vector<PathResult> results;

    for (const auto& airport : destinationAirports) {
        PathResult res = dijkstra(origin, airport, useDistance);

        if (!res.path.empty()) {
            results.push_back(res);
        }
    }

    if (results.empty()) {
        std::cout << "No paths found to destination state.\n";
    }

    return results;
}

// Shortest path with max stops (modified BFS/Dijkstra hybrid)
PathResult Graph::shortestPathWithStops(const std::string& origin,
                                         const std::string& destination,
                                         int maxStops,
                                         bool useDistance) {

    struct Node {
        std::string airport;
        double cost;
        int stops;
        std::vector<std::string> path;
    };

    std::queue<Node> q;
    q.push({origin, 0, 0, {origin}});

    PathResult bestResult;
    bestResult.totalWeight = std::numeric_limits<double>::infinity();

    while (!q.empty()) {
        Node current = q.front();
        q.pop();

        if (current.airport == destination &&
            current.cost < bestResult.totalWeight) {
            bestResult.path = current.path;
            bestResult.totalWeight = current.cost;
        }

        if (current.stops > maxStops) continue;

        for (const Edge& edge : adjList[current.airport]) {
            double weight = useDistance ? edge.distance : edge.cost;

            Node next = current;
            next.airport = edge.destination;
            next.cost += weight;
            next.stops++;
            next.path.push_back(edge.destination);

            q.push(next);
        }
    }

    if (bestResult.path.empty()) {
        std::cout << "No path found within stop limit.\n";
    }

    return bestResult;
}

// Print path
void Graph::printPath(const PathResult& result) {
    if (result.path.empty()) {
        std::cout << "Empty path.\n";
        return;
    }

    for (size_t i = 0; i < result.path.size(); i++) {
        std::cout << result.path[i];
        if (i != result.path.size() - 1) std::cout << " -> ";
    }

    std::cout << "\nTotal Weight: " << result.totalWeight << "\n";
}