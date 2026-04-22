#include "Airport_Graph.h"
#include <iostream>
#include <fstream>
#include <sstream>

// Helper function to get or create airport entry in adjacency list
std::vector<Edge>& getOrCreateAirport(
    std::vector<std::pair<std::string, std::vector<Edge>>>& adjList,
    const std::string& airport) {
    for (auto& pair : adjList) {
        if (pair.first == airport) {
            return pair.second;
        }
    }
    adjList.push_back({airport, std::vector<Edge>()});
    return adjList.back().second;
}

// Helper function to find airport entry in adjacency list
std::vector<Edge>* findAirport(
    std::vector<std::pair<std::string, std::vector<Edge>>>& adjList,
    const std::string& airport) {
    for (auto& pair : adjList) {
        if (pair.first == airport) {
            return &pair.second;
        }
    }
    return nullptr;
}

Graph::Graph() {}

// Add edge to graph
void Graph::addEdge(const std::string& origin,
                    const std::string& destination,
                    double distance,
                    double cost) {
    std::vector<Edge>& edges = getOrCreateAirport(adjList, origin);
    edges.push_back(Edge(destination, distance, cost));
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

    std::vector<std::pair<std::string, double>> dist;
    std::vector<std::pair<std::string, std::string>> prev;
    const double INF = 1e9;

    // Initialize distances
    for (auto& pair : adjList) {
        dist.push_back({pair.first, INF});
        prev.push_back({pair.first, ""});
    }

    // Set start distance to 0
    for (auto& p : dist) {
        if (p.first == start) {
            p.second = 0;
            break;
        }
    }

    // Vector to track visited nodes
    std::vector<std::string> visited;

    // Process all nodes
    for (size_t i = 0; i < adjList.size(); i++) {
        std::string current;
        double minDist = INF;
        int minIdx = -1;

        // Find unvisited node with minimum distance
        for (size_t j = 0; j < dist.size(); j++) {
            bool isVisited = false;
            for (const auto& v : visited) {
                if (v == dist[j].first) {
                    isVisited = true;
                    break;
                }
            }
            if (!isVisited && dist[j].second < minDist) {
                minDist = dist[j].second;
                current = dist[j].first;
                minIdx = j;
            }
        }

        if (minIdx == -1 || minDist == INF) break;

        visited.push_back(current);

        if (current == end) break;

        // Find edges for current node
        std::vector<Edge>* edges = nullptr;
        for (auto& pair : adjList) {
            if (pair.first == current) {
                edges = &pair.second;
                break;
            }
        }

        if (edges) {
            for (const Edge& edge : *edges) {
                double weight = useDistance ? edge.distance : edge.cost;
                double newDist = minDist + weight;

                for (size_t j = 0; j < dist.size(); j++) {
                    if (dist[j].first == edge.destination && newDist < dist[j].second) {
                        dist[j].second = newDist;
                        for (auto& p : prev) {
                            if (p.first == edge.destination) {
                                p.second = current;
                                break;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }

    PathResult result;

    // Find end distance
    double endDist = INF;
    for (const auto& d : dist) {
        if (d.first == end) {
            endDist = d.second;
            break;
        }
    }

    if (endDist == INF) {
        std::cout << "No path exists.\n";
        return result;
    }

    // Reconstruct path
    std::string current = end;
    while (current != start) {
        result.path.push_back(current);
        for (const auto& p : prev) {
            if (p.first == current) {
                current = p.second;
                break;
            }
        }
    }
    result.path.push_back(start);

    // Reverse path manually
    std::vector<std::string> reversed;
    for (int i = result.path.size() - 1; i >= 0; i--) {
        reversed.push_back(result.path[i]);
    }
    result.path = reversed;

    result.totalWeight = endDist;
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

    std::vector<Node> q;
    q.push_back({origin, 0, 0, {origin}});

    PathResult bestResult;
    const double INF = 1e9;
    bestResult.totalWeight = INF;

    size_t frontIdx = 0;
    while (frontIdx < q.size()) {
        Node current = q[frontIdx];
        frontIdx++;

        if (current.airport == destination &&
            current.cost < bestResult.totalWeight) {
            bestResult.path = current.path;
            bestResult.totalWeight = current.cost;
        }

        if (current.stops > maxStops) continue;

        // Find edges for current node
        std::vector<Edge>* edges = nullptr;
        for (auto& pair : adjList) {
            if (pair.first == current.airport) {
                edges = &pair.second;
                break;
            }
        }

        if (edges) {
            for (const Edge& edge : *edges) {
                double weight = useDistance ? edge.distance : edge.cost;

                Node next = current;
                next.airport = edge.destination;
                next.cost += weight;
                next.stops++;
                next.path.push_back(edge.destination);

                q.push_back(next);
            }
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