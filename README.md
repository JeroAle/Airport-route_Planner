# Airport Route Mapping System

A C++ application that models airports and flight routes as a weighted graph. It loads route data from a CSV-style text file and allows users to analyze travel paths by distance, cost, stops, and connectivity.

## Features

* Find the shortest route by distance
* Find the cheapest route by cost
* Search for routes to airports within a selected state
* Find routes with a maximum number of stops
* Rank airports by total connections
* Generate minimum spanning trees using Prim’s and Kruskal’s algorithms

## Technologies

* C++
* Graph data structures
* Dijkstra’s algorithm
* Prim’s algorithm
* Kruskal’s algorithm
* Union-Find
* CSV parsing
* Object-oriented programming

## Project Structure

```text
PlaneMapping_Proj/
├── Airport.cpp
├── Airport.h
├── airports.txt
├── main.cpp
└── README.md
```

## How It Works

The airport network is stored as an adjacency list. Each route contains a destination, distance, and cost.

Dijkstra’s algorithm is used to calculate the shortest or cheapest route. Prim’s and Kruskal’s algorithms generate minimum spanning trees after the directed flight data is converted into an undirected graph.

## Compile

```bash
g++ -std=c++11 main.cpp Airport.cpp -o airport_mapper
```

## Run

### Windows

```bash
airport_mapper.exe
```

### macOS or Linux

```bash
./airport_mapper
```

Keep `airports.txt` in the same directory as the executable.

## Future Improvements

* Interactive map visualization
* Faster airport lookups using hash maps
* Priority-queue-based route searching
* Web-based interface
* Route result exporting

## Contributors
Jeriel Aleman
Gabe
