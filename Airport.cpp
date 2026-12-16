#include "Airport.h"
#include <iostream>
#include <fstream>

using namespace std;


/* =====================================================
   HELPER FUNCTIONS
   ===================================================== */


/* ---------- getStateFromCity ---------- */
// extracts the state abbreviation from a string like "City, ST"
// example: "Allentown, PA" -> "PA"
string getStateFromCity(const string& cityState) {

    // find the comma that separates city and state
    size_t commaPos = cityState.find(','); 
 
    // if there is no comma, return empty
    if (commaPos == string::npos) {
        return "";
    }

    // get substring after the comma
    string state = cityState.substr(commaPos + 1);

    // remove leading spaces (ex: " PA" -> "PA")
    while (!state.empty() && state[0] == ' ') {
        state.erase(0, 1);
    }

    return state;
}


/* ---------- setAirportState ---------- */
// stores the state abbreviation for a specific airport
// this allows us to later search airports by state
void setAirportState(vector<EdgePort>& adjList,
                     const string& airport,
                     const string& state) {

    for (auto& port : adjList) {

        if (port.airport == airport) {

            port.state = state;

            return;
        }
    }
}


/* ---------- getOrCreateAirport ---------- */
// Checks if airport exists and creates airport if not
// Returns edges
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


/* ---------- findAirport ---------- */
// Only checks if airport exists
// returns null if not and edges if exist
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


/* ---------- getAirportIndex ---------- */
// find index of airport in adjacency list
// used by Kruskal to map airport code → index
int getAirportIndex(vector<EdgePort>& adjList, const string& airport) {
    for (size_t i = 0; i < adjList.size(); i++) {
        if (adjList[i].airport == airport) {
            return i;
        }
    }
    return -1;
}



/* =====================================================
   GRAPH CONSTRUCTION
   ===================================================== */


/* ---------- Graph Constructor ---------- */
Graph::Graph() {}



/* ---------- addEdge ---------- */
// add edge
// adds a directed flight from origin → destination
void Graph::addEdge(const string& origin,
                    const string& destination,
                    double distance,
                    double cost) {

    getOrCreateAirport(adjList, destination);
    vector<Edge>& edges = getOrCreateAirport(adjList, origin);

    edges.push_back(Edge(destination, distance, cost));
}



/* ---------- loadFromCSV ---------- */
// load CSV
// reads airport flight data and builds the graph
void Graph::loadFromCSV(const string& filename) {

    ifstream file(filename);
    string line;

    if (!file.is_open()) {
        cerr << "Error: Could not open file.\n";
        return;
    }

    getline(file, line);

    while (getline(file, line)) {

        if (line.empty()) continue;

        vector<string> fields;
        string current;
        bool inQuotes = false;

        for (char ch : line) {

            if (ch == '"') {
                inQuotes = !inQuotes;
            }

            else if (ch == ',' && !inQuotes) {
                fields.push_back(current);
                current.clear();
            }

            else {
                current += ch;
            }
        }

        fields.push_back(current);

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

        string originState = getStateFromCity(fields[2]);
        string destinationState = getStateFromCity(fields[3]);

        setAirportState(adjList, origin, originState);
        setAirportState(adjList, destination, destinationState);
    }

    file.close();
}



/* =====================================================
   SHORTEST PATH ALGORITHMS
   ===================================================== */


/* ---------- dijkstra ---------- */
// Dijkstra shortest path algorithm
// finds minimum path based on distance OR cost
PathResult Graph::dijkstra(const string& start,
                           const string& end,
                           bool useDistance) {

    // Step 1: create structures to track distances and previous nodes
    vector<pair<string,double>> dist;      // airport + best known distance
    vector<pair<string,string>> prev;      // airport + previous airport in path

    const double INF = 1e9;                // large number representing infinity

    // Step 2: initialize all airports with infinite distance
    for (auto& port : adjList) {
        dist.push_back({port.airport, INF});
        prev.push_back({port.airport, ""});
    }

    bool startFound = false;
    bool endFound = false;

    // Step 3: set starting airport distance to 0
    for (auto& p : dist) {
        if (p.first == start) {
            p.second = 0;
            startFound = true;
        }
        if (p.first == end) {
            endFound = true;
        }
    }

    // Step 4: check if airports exist
    if (!startFound || !endFound) {
        cout << "Invalid airport code.\n";
        PathResult result;
        return result;
    }

    vector<string> visited;   // stores airports already processed

    // Step 5: main loop of Dijkstra
    for (size_t i = 0; i < adjList.size(); i++) {

        string current;
        double minDist = INF;
        int minIdx = -1;

        // Step 6: find the unvisited airport with the smallest distance
        for (size_t j = 0; j < dist.size(); j++) {

            bool isVisited = false;

            // check if airport already visited
            for (const auto& v : visited) {
                if (v == dist[j].first) {
                    isVisited = true;
                    break;
                }
            }

            // update smallest distance
            if (!isVisited && dist[j].second < minDist) {
                minDist = dist[j].second;
                current = dist[j].first;
                minIdx = j;
            }
        }

        // Step 7: if no reachable airport remains, stop
        if (minIdx == -1 || minDist == INF) break;

        // mark airport as visited
        visited.push_back(current);

        // if destination reached, stop early
        if (current == end) break;

        // Step 8: get neighbors (outgoing flights)
        vector<Edge>* edges = findAirport(adjList, current);

        if (edges) {

            for (const Edge& edge : *edges) {

                // Step 9: choose distance or cost as weight
                double weight = useDistance ? edge.distance : edge.cost;

                // calculate possible new distance
                double newDist = minDist + weight;

                // Step 10: relax edges (update neighbor distances)
                for (size_t j = 0; j < dist.size(); j++) {

                    if (dist[j].first == edge.destination &&
                        newDist < dist[j].second) {

                        // update shorter distance
                        dist[j].second = newDist;

                        // store previous airport for path reconstruction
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

    // Step 11: find final distance to destination
    for (const auto& d : dist) {
        if (d.first == end) {
            endDist = d.second;
            break;
        }
    }

    // if destination unreachable
    if (endDist == INF) {
        return result;
    }

    // Step 12: reconstruct path using prev array
    string current = end;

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

        // safety check if path cannot be reconstructed
        if (!foundPrev || current == "") {
            result.path.clear();
            return result;
        }
    }

    // add starting airport
    result.path.push_back(start);

    // Step 13: reverse the path so it goes start → destination
    vector<string> reversed;

    for (int i = result.path.size() - 1; i >= 0; i--) {
        reversed.push_back(result.path[i]);
    }

    result.path = reversed;
    result.totalWeight = endDist;   // store final distance or cost

    return result;
}

/* =========================
   Shortest Path Features
   ========================= */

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

vector<PathResult> Graph::shortestPathsToState(const string& origin,
                                               const string& destinationState,
                                               bool useDistance) {
    vector<PathResult> results;

    for (const auto& port : adjList) {
        if (port.state == destinationState) {
            PathResult res = dijkstra(origin, port.airport, useDistance);

            if (!res.path.empty()) {
                results.push_back(res);
            }
        }
    }

    if (results.empty()) {
        cout << "No paths found from "
             << origin
             << " to airports in "
             << destinationState
             << ".\n";
    }

    return results;
}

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

void Graph::printPath(const PathResult& result) {
    if (result.path.empty()) {
        cout << "Empty path.\n";
        return;
    }

    for (size_t i = 0; i < result.path.size(); i++) {
        cout << result.path[i];

        if (i != result.path.size() - 1) {
            cout << " -> ";
        }
    }

    cout << "\nTotal Weight: "
         << result.totalWeight << "\n";
}

/* =========================
   Airport Connections
   ========================= */

void Graph::countConnections() {

    // Vector that will store each airport and its total number of connections
    vector<AirportConnections> totals;

    // Loop through every airport in the adjacency list
    for (auto& port : adjList) {

        // Count outbound flights (edges leaving this airport)
        int outbound = port.edges.size();

        // Initialize inbound flight counter
        int inbound = 0;

        // Check every other airport in the graph
        for (auto& other : adjList) {

            // Look through all of their outgoing edges
            for (auto& edge : other.edges) {

                // If an edge's destination is the current airport,
                // that means a flight is arriving here (inbound connection)
                if (edge.destination == port.airport) {
                    inbound++;
                }
            }
        }

        // Create a struct to store the airport and its total connections
        AirportConnections item;

        // Save airport name
        item.airport = port.airport;

        // Total connections = inbound flights + outbound flights
        item.connections = inbound + outbound;

        // Add the result to the totals vector
        totals.push_back(item);
    }

    // Sort airports by number of connections (highest first)
    // This is a simple selection-style sorting approach
    for (size_t i = 0; i < totals.size(); i++) {
        for (size_t j = i + 1; j < totals.size(); j++) {

            // If airport j has more connections than airport i, swap them
            if (totals[j].connections > totals[i].connections) {
                AirportConnections temp = totals[i];
                totals[i] = totals[j];
                totals[j] = temp;
            }
        }
    }

    // Print header
    cout << "\nAirport connections (highest first):\n";

    // Output the sorted list of airports and their connection counts
    for (auto& p : totals) {
        cout << p.airport << " : " << p.connections << endl;
    }
}

/* =========================
   Undirected Graph
   ========================= */

Graph Graph::makeUndirectedGraph() {
    Graph undirected;

    for (size_t i = 0; i < adjList.size(); i++) {
        string u = adjList[i].airport;

        for (size_t j = i + 1; j < adjList.size(); j++) {
            string v = adjList[j].airport;

            bool foundUV = false;
            bool foundVU = false;

            double costUV = 0;
            double costVU = 0;

            for (const auto& edge : adjList[i].edges) {
                if (edge.destination == v) {
                    foundUV = true;
                    costUV = edge.cost;
                    break;
                }
            }

            for (const auto& edge : adjList[j].edges) {
                if (edge.destination == u) {
                    foundVU = true;
                    costVU = edge.cost;
                    break;
                }
            }

            if (foundUV && !foundVU) {
                undirected.addEdge(u, v, 0, costUV);
                undirected.addEdge(v, u, 0, costUV);
            }
            else if (!foundUV && foundVU) {
                undirected.addEdge(u, v, 0, costVU);
                undirected.addEdge(v, u, 0, costVU);
            }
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

/* =========================
   Prim MST
   ========================= */

void Graph::primMST() {
    if (adjList.empty()) return;

    vector<string> visited;
    visited.push_back(adjList[0].airport);

    double totalCost = 0;

    cout << "\nPrim MST edges:\n";

    while (visited.size() < adjList.size()) {
        double bestCost = 1e9;
        string bestFrom;
        string bestTo;

        for (const auto& u : visited) {
            vector<Edge>* edges = findAirport(adjList, u);

            if (!edges) continue;

            for (const auto& edge : *edges) {
                bool alreadyVisited = false;

                for (const auto& v : visited) {
                    if (v == edge.destination) {
                        alreadyVisited = true;
                        break;
                    }
                }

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

        cout << bestFrom << " -> "
             << bestTo
             << " cost "
             << bestCost << endl;

        totalCost += bestCost;
        visited.push_back(bestTo);
    }

    cout << "Total MST Cost: " << totalCost << endl;
}

/* =========================
   Kruskal MST / Airport Groups
   ========================= */

AirportGroups::AirportGroups(int n) {
    parent.resize(n);

    for (int i = 0; i < n; i++) {
        parent[i] = i;
    }
}

int AirportGroups::find(int x) {
    if (parent[x] == x) {
        return x;
    }

    return find(parent[x]);
}

void AirportGroups::unite(int a, int b) {
    int rootA = find(a);
    int rootB = find(b);

    if (rootA != rootB) {
        parent[rootB] = rootA;
    }
}

void Graph::kruskalMST() {
    vector<MSTEdge> edges;

    for (size_t i = 0; i < adjList.size(); i++) {
        string u = adjList[i].airport;

        for (const auto& edge : adjList[i].edges) {
            string v = edge.destination;

            if (u < v) {
                MSTEdge e;
                e.from = u;
                e.to = v;
                e.cost = edge.cost;

                edges.push_back(e);
            }
        }
    }

    for (size_t i = 0; i < edges.size(); i++) {
        for (size_t j = i + 1; j < edges.size(); j++) {
            if (edges[j].cost < edges[i].cost) {
                MSTEdge temp = edges[i];
                edges[i] = edges[j];
                edges[j] = temp;
            }
        }
    }

    AirportGroups groups(adjList.size());

    double totalCost = 0;
    size_t edgesUsed = 0;

    cout << "\nKruskal MST edges:\n";

    for (const auto& edge : edges) {
        int u = getAirportIndex(adjList, edge.from);
        int v = getAirportIndex(adjList, edge.to);

        if (u == -1 || v == -1) continue;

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

    if (edgesUsed + 1 < adjList.size()) {
        cout << "Graph is disconnected. Minimum spanning forest shown." << endl;
    }

    cout << "Total MST Cost: " << totalCost << endl;
}