#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

enum class RoutingMode {
    SHORTEST_DISTANCE = 1,
    FASTEST_TIME = 2,
    CHEAPEST_COST = 3,
    CUSTOM_WEIGHTED = 4
};

struct Edge {
    std::string to;
    std::string transportType;
    double distance;
    double time;
    double cost;
};

struct ConstraintOptions {
    std::unordered_set<std::string> avoidedNodes;
    std::unordered_set<std::string> avoidedTransportTypes;
};

struct PathResult {
    bool found = false;
    std::vector<std::string> path;
    std::vector<std::string> transportSequence;
    double totalDistance = 0.0;
    double totalTime = 0.0;
    double totalCost = 0.0;
    double optimizedWeight = 0.0;
    long long executionMicroseconds = 0;
};

class Graph {
public:
    bool loadFromFile(const std::string& filename, std::string& errorMessage);
    void addEdge(const std::string& from,
                 const std::string& to,
                 const std::string& transportType,
                 double distance,
                 double time,
                 double cost);

    bool hasNode(const std::string& node) const;
    bool resolveNodeName(const std::string& input, std::string& resolvedNode) const;
    std::vector<std::string> getAllNodes() const;
    const std::vector<Edge>& getNeighbors(const std::string& node) const;
    std::size_t getNodeCount() const;
    std::size_t getUndirectedEdgeCount() const;

private:
    std::unordered_map<std::string, std::vector<Edge> > adjacencyList;
    std::unordered_map<std::string, std::string> normalizedNodeNames;
};

double computeEdgeWeight(const Edge& edge,
                         RoutingMode mode,
                         double distanceWeight = 1.0,
                         double timeWeight = 1.0,
                         double costWeight = 1.0);

PathResult runDijkstra(const Graph& graph,
                       const std::string& source,
                       const std::string& destination,
                       RoutingMode mode,
                       const ConstraintOptions& constraints,
                       double distanceWeight = 1.0,
                       double timeWeight = 1.0,
                       double costWeight = 1.0);

std::string routingModeToString(RoutingMode mode);

#endif
