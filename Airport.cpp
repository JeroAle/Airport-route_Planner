#include "Airport_Graph.h"
#include <iostream>
#include <fstream>
#include <sstream>

using namespace std;


// get or create airport
vector<Edge>& getOrCreateAirport(
    vector<EdgePort>& adjList,
    const string& airport) {

    for (auto& port : adjList) {
        if (port.airport == airport) {
            return port.edges;
        }
    }

    EdgePort newPort;
    newPort.airport = airport;

    adjList.push_back(newPort);

    return adjList.back().edges;
}


// find airport
vector<Edge>* findAirport(
    vector<EdgePort>& adjList,
    const string& airport) {

    for (auto& port : adjList) {
        if (port.airport == airport) {
            return &port.edges;
        }
    }

    return nullptr;
}


Graph::Graph() {}


// add edge
void Graph::addEdge(const string& origin,
                    const string& destination,
                    double distance,
                    double cost) {

    vector<Edge>& edges = getOrCreateAirport(adjList, origin);
    edges.push_back(Edge(destination, distance, cost));
}


// load CSV
void Graph::loadFromCSV(const string& filename) {

    ifstream file(filename);
    string line;

    if (!file.is_open()) {
        cerr << "Error: Could not open file.\n";
        return;
    }

    getline(file, line); // skip header

    while (getline(file, line)) {

        stringstream ss(line);

        string origin, destination;
        string origin_city, destination_city;
        string temp;

        double distance, cost;

        getline(ss, origin, ',');
        getline(ss, destination, ',');
        getline(ss, origin_city, ',');
        getline(ss, destination_city, ',');
        getline(ss, temp, ',');
        distance = stod(temp);
        getline(ss, temp, ',');
        cost = stod(temp);

        addEdge(origin, destination, distance, cost);
    }

    file.close();
}


// Dijkstra
PathResult Graph::dijkstra(const string& start,
                           const string& end,
                           bool useDistance) {

    vector<pair<string,double>> dist;
    vector<pair<string,string>> prev;

    const double INF = 1e9;

    for (auto& port : adjList) {
        dist.push_back({port.airport, INF});
        prev.push_back({port.airport, ""});
    }

    for (auto& p : dist) {
        if (p.first == start) {
            p.second = 0;
            break;
        }
    }

    vector<string> visited;

    for (size_t i = 0; i < adjList.size(); i++) {

        string current;
        double minDist = INF;
        int minIdx = -1;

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

        vector<Edge>* edges = findAirport(adjList, current);

        if (edges) {

            for (const Edge& edge : *edges) {

                double weight = useDistance ? edge.distance : edge.cost;
                double newDist = minDist + weight;

                for (size_t j = 0; j < dist.size(); j++) {

                    if (dist[j].first == edge.destination &&
                        newDist < dist[j].second) {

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

    double endDist = INF;

    for (const auto& d : dist) {
        if (d.first == end) {
            endDist = d.second;
            break;
        }
    }

    if (endDist == INF) {
        cout << "No path exists.\n";
        return result;
    }

    string current = end;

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

    vector<string> reversed;

    for (int i = result.path.size() - 1; i >= 0; i--) {
        reversed.push_back(result.path[i]);
    }

    result.path = reversed;
    result.totalWeight = endDist;

    return result;
}


// shortest path
PathResult Graph::shortestPath(const string& origin,
                               const string& destination,
                               bool useDistance) {

    PathResult result = dijkstra(origin, destination, useDistance);

    if (result.path.empty()) {
        cout << "No path found from "
             << origin << " to "
             << destination << ".\n";
    }

    return result;
}


// paths to state
vector<PathResult> Graph::shortestPathsToState(
    const string& origin,
    const vector<string>& destinationAirports,
    bool useDistance) {

    vector<PathResult> results;

    for (const auto& airport : destinationAirports) {

        PathResult res = dijkstra(origin, airport, useDistance);

        if (!res.path.empty()) {
            results.push_back(res);
        }
    }

    if (results.empty()) {
        cout << "No paths found to destination state.\n";
    }

    return results;
}


// stop-limited path
PathResult Graph::shortestPathWithStops(const string& origin,
                                         const string& destination,
                                         int maxStops,
                                         bool useDistance) {

    struct Node {
        string airport;
        double cost;
        int stops;
        vector<string> path;
    };

    vector<Node> q;
    q.push_back({origin,0,0,{origin}});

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

        vector<Edge>* edges = findAirport(adjList, current.airport);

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
        cout << "No path found within stop limit.\n";
    }

    return bestResult;
}


// print path
void Graph::printPath(const PathResult& result) {

    if (result.path.empty()) {
        cout << "Empty path.\n";
        return;
    }

    for (size_t i = 0; i < result.path.size(); i++) {

        cout << result.path[i];

        if (i != result.path.size() - 1)
            cout << " -> ";
    }

    cout << "\nTotal Weight: "
         << result.totalWeight << "\n";
}