#include "Airport.h"
#include <iostream>
#include <fstream>
#include <sstream>

using namespace std;


// get or create airport and return edges
// this function searches the adjacency list for an airport
// if found → return its edge list
// if not found → create it and return the new edge list
vector<Edge>& getOrCreateAirport(
    vector<EdgePort>& adjList,
    const string& airport) {

    // check if airport already exists
    for (auto& port : adjList) {
        if (port.airport == airport) {
            return port.edges; // return existing edge list
        }
    }

    // airport not found → create new entry
    EdgePort newPort;
    newPort.airport = airport;

    adjList.push_back(newPort);

    // return edges of newly created airport
    return adjList.back().edges;
}


// find airport
// returns pointer to the edge list for an airport
// if airport does not exist → return nullptr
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


// find index of airport in adjacency list
// used by Kruskal to map airport code → index
int getAirportIndex(vector<EdgePort>& adjList, const string& airport) {
    for (int i = 0; i < adjList.size(); i++) {
        if (adjList[i].airport == airport) {
            return i;
        }
    }
    return -1;
}


Graph::Graph() {}


// add edge
// adds a directed flight from origin → destination
void Graph::addEdge(const string& origin,
                    const string& destination,
                    double distance,
                    double cost) {

    // get origin airport edges
    vector<Edge>& edges = getOrCreateAirport(adjList, origin);

    // ensure destination airport exists
    getOrCreateAirport(adjList, destination);

    // add new edge
    edges.push_back(Edge(destination, distance, cost));
}


// load CSV
// reads airport flight data and builds the graph
void Graph::loadFromCSV(const string& filename) {

    ifstream file(filename);
    string line;

    if (!file.is_open()) {
        cerr << "Error: Could not open file.\n";
        return;
    }

    getline(file, line); // skip header row

    while (getline(file, line)) {

        if (line.empty()) continue;

        vector<string> fields;
        string current;
        bool inQuotes = false;

        // parse CSV manually so commas inside quotes are ignored
        for (char ch : line) {

            if (ch == '"') {
                inQuotes = !inQuotes;
            }

            // comma outside quotes = new field
            else if (ch == ',' && !inQuotes) {
                fields.push_back(current);
                current.clear();
            }

            else {
                current += ch;
            }
        }

        fields.push_back(current);

        // skip malformed rows
        if (fields.size() < 6) {
            continue;
        }

        string origin = fields[0];
        string destination = fields[1];

        double distance = 0;
        double cost = 0;

        try {
            distance = stod(fields[4]);
            cost = stod(fields[5]);
        }

        catch (...) {
            cout << "Bad row skipped: " << line << endl;
            continue;
        }

        addEdge(origin, destination, distance, cost);
    }

    file.close();
}


// Dijkstra shortest path algorithm
// finds minimum path based on distance OR cost
PathResult Graph::dijkstra(const string& start,
                           const string& end,
                           bool useDistance) {

    vector<pair<string,double>> dist;   // airport + best known distance
    vector<pair<string,string>> prev;   // airport + previous airport in path

    const double INF = 1e9; // represents unreachable

    // initialize all airports
    for (auto& port : adjList) {
        dist.push_back({port.airport, INF});
        prev.push_back({port.airport, ""});
    }

    bool startFound = false;
    bool endFound = false;

    // find start airport
    for (auto& p : dist) {
        if (p.first == start) {
            p.second = 0; // distance from start to itself = 0
            startFound = true;
        }
        if (p.first == end) {
            endFound = true;
        }
    }

    // invalid airport codes
    if (!startFound || !endFound) {
        cout << "Invalid airport code.\n";
        PathResult result;
        return result;
    }

    vector<string> visited;

    // process airports
    for (size_t i = 0; i < adjList.size(); i++) {

        string current;
        double minDist = INF;
        int minIdx = -1;

        // find unvisited airport with smallest distance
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

        // no reachable airports left
        if (minIdx == -1 || minDist == INF) break;

        visited.push_back(current);

        if (current == end) break;

        vector<Edge>* edges = findAirport(adjList, current);

        if (edges) {

            for (const Edge& edge : *edges) {

                // choose weight type
                double weight = useDistance ? edge.distance : edge.cost;

                double newDist = minDist + weight;

                // relax edges
                for (size_t j = 0; j < dist.size(); j++) {

                    if (dist[j].first == edge.destination &&
                        newDist < dist[j].second) {

                        dist[j].second = newDist;

                        // store previous airport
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

    // find distance to destination
    for (const auto& d : dist) {
        if (d.first == end) {
            endDist = d.second;
            break;
        }
    }

    if (endDist == INF) {
        return result;
    }

    string current = end;

    // reconstruct path backwards
    while (current != start) {

        result.path.push_back(current);

        bool foundPrev = false;

        for (const auto& p : prev) {
            if (p.first == current) {
                current = p.second;
                foundPrev = true;
                break;
            }
        }

        if (!foundPrev || current == "") {
            result.path.clear();
            return result;
        }
    }

    result.path.push_back(start);

    vector<string> reversed;

    // reverse path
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

void Graph::countConnections() {

    vector<AirportConnections> totals;

    for (auto& port : adjList) {

        int outbound = port.edges.size();
        int inbound = 0;

        for (auto& other : adjList) {
            for (auto& edge : other.edges) {
                if (edge.destination == port.airport) {
                    inbound++;
                }
            }
        }

        AirportConnections item;
        item.airport = port.airport;
        item.connections = inbound + outbound;

        totals.push_back(item);
    }

    // sort highest → lowest
    for (int i = 0; i < totals.size(); i++) {
        for (int j = i + 1; j < totals.size(); j++) {

            if (totals[j].connections > totals[i].connections) {

                AirportConnections temp = totals[i];
                totals[i] = totals[j];
                totals[j] = temp;
            }
        }
    }

    cout << "\nAirport connections (highest first):\n";

    for (auto& p : totals) {
        cout << p.airport << " : " << p.connections << endl;
    }
}
Graph Graph::makeUndirectedGraph() {

    Graph undirected;

    for (int i = 0; i < adjList.size(); i++) {
        string u = adjList[i].airport;

        for (int j = i + 1; j < adjList.size(); j++) {
            string v = adjList[j].airport;

            bool foundUV = false;
            bool foundVU = false;

            double costUV = 0;
            double costVU = 0;

            // check if u -> v exists
            for (const auto& edge : adjList[i].edges) {
                if (edge.destination == v) {
                    foundUV = true;
                    costUV = edge.cost;
                    break;
                }
            }

            // check if v -> u exists
            for (const auto& edge : adjList[j].edges) {
                if (edge.destination == u) {
                    foundVU = true;
                    costVU = edge.cost;
                    break;
                }
            }

            // case 1: only u -> v exists
            if (foundUV && !foundVU) {
                undirected.addEdge(u, v, 0, costUV);
                undirected.addEdge(v, u, 0, costUV);
            }

            // case 2: only v -> u exists
            else if (!foundUV && foundVU) {
                undirected.addEdge(u, v, 0, costVU);
                undirected.addEdge(v, u, 0, costVU);
            }

            // case 3: both exist, keep smaller cost
            else if (foundUV && foundVU) {
                double minCost = costUV;
                if (costVU < minCost) {
                    minCost = costVU;
                }

                undirected.addEdge(u, v, 0, minCost);
                undirected.addEdge(v, u, 0, minCost);
            }
        }
    }

    return undirected;
}
// Prim Minimum Spanning Tree
// builds cheapest network connecting all airports
void Graph::primMST() {

    if (adjList.empty()) return;

    vector<string> visited;
    visited.push_back(adjList[0].airport); // start with first airport

    double totalCost = 0;

    cout << "\nPrim MST edges:\n";

    while (visited.size() < adjList.size()) {

        double bestCost = 1e9;
        string bestFrom;
        string bestTo;

        // search edges leaving visited set
        for (const auto& u : visited) {

            vector<Edge>* edges = findAirport(adjList, u);

            if (!edges) continue;

            for (const auto& edge : *edges) {

                bool alreadyVisited = false;

                // check if destination already in tree
                for (const auto& v : visited) {
                    if (v == edge.destination) {
                        alreadyVisited = true;
                        break;
                    }
                }

                // choose smallest edge
                if (!alreadyVisited && edge.cost < bestCost) {
                    bestCost = edge.cost;
                    bestFrom = u;
                    bestTo = edge.destination;
                }
            }
        }

        if (bestCost == 1e9) {
            cout << "Graph is disconnected. MST cannot be formed." << endl;
            return;
        }

        cout << bestFrom << " -> " << bestTo
             << " cost " << bestCost << endl;

        totalCost += bestCost;
        visited.push_back(bestTo);
    }

    cout << "Total MST Cost: " << totalCost << endl;
}

// create n separate airport groups
AirportGroups::AirportGroups(int n) {

    parent.resize(n); // allocate space for n airports

    // initially each airport is its own group
    for (int i = 0; i < n; i++) {
        parent[i] = i;
    }
}


// find the root parent of airport x
int AirportGroups::find(int x) {

    // if x is its own parent, it is the root
    if (parent[x] == x) {
        return x;
    }

    // otherwise keep following parent pointers
    return find(parent[x]);
}


// merge two airport groups together
void AirportGroups::unite(int a, int b) {

    // find the root group for each airport
    int rootA = find(a);
    int rootB = find(b);

    // if they are in different groups
    if (rootA != rootB) {

        // attach group B under group A
        parent[rootB] = rootA;
    }
}

// Kruskal Minimum Spanning Tree
// selects cheapest edges without creating cycles
void Graph::kruskalMST() {

    vector<MSTEdge> edges;

    // collect undirected edges
    for (int i = 0; i < adjList.size(); i++) {

        string u = adjList[i].airport;

        for (const auto& edge : adjList[i].edges) {

            string v = edge.destination;

            // keep only one copy of each edge
            if (u < v) {
                MSTEdge e;
                e.from = u;
                e.to = v;
                e.cost = edge.cost;

                edges.push_back(e);
            }
        }
    }

    // sort edges by cost
    for (int i = 0; i < edges.size(); i++) {
        for (int j = i + 1; j < edges.size(); j++) {

            if (edges[j].cost < edges[i].cost) {

                MSTEdge temp = edges[i];
                edges[i] = edges[j];
                edges[j] = temp;
            }
        }
    }

    AirportGroups groups(adjList.size());

    double totalCost = 0;
    int edgesUsed = 0;

    cout << "\nKruskal MST edges:\n";

    for (const auto& edge : edges) {

        int u = getAirportIndex(adjList, edge.from);
        int v = getAirportIndex(adjList, edge.to);

        if (u == -1 || v == -1) continue;

        // add edge only if it does not form a cycle
        if (groups.find(u) != groups.find(v)) {

            groups.unite(u, v);

            cout << edge.from << " -> "
                 << edge.to
                 << " cost "
                 << edge.cost << endl;

            totalCost += edge.cost;
            edgesUsed++;
        }
    }

    if (edgesUsed < adjList.size() - 1) {
        cout << "Graph is disconnected. Minimum spanning forest shown." << endl;
    }

    cout << "Total MST Cost: " << totalCost << endl;
}