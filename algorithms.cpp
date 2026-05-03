#include "graph.h"

#include <chrono>
#include <functional>
#include <limits>
#include <queue>
#include <unordered_map>

namespace {

typedef std::pair<double, std::string> QueueState;

bool isBlockedByConstraints(const Edge& edge,
                            const std::string& destination,
                            const ConstraintOptions& constraints) {
    if (constraints.avoidedTransportTypes.find(edge.transportType) !=
        constraints.avoidedTransportTypes.end()) {
        return true;
    }

    return edge.to != destination &&
           constraints.avoidedNodes.find(edge.to) != constraints.avoidedNodes.end();
}

void accumulatePathTotals(const Graph& graph, PathResult& result) {
    for (std::size_t i = 0; i + 1 < result.path.size(); ++i) {
        const std::string& from = result.path[i];
        const std::string& to = result.path[i + 1];
        const std::string& transportType = result.transportSequence[i];
        const std::vector<Edge>& neighbors = graph.getNeighbors(from);

        for (std::size_t j = 0; j < neighbors.size(); ++j) {
            const Edge& edge = neighbors[j];
            if (edge.to == to && edge.transportType == transportType) {
                result.totalDistance += edge.distance;
                result.totalTime += edge.time;
                result.totalCost += edge.cost;
                break;
            }
        }
    }
}

}  // namespace

double computeEdgeWeight(const Edge& edge,
                         RoutingMode mode,
                         double distanceWeight,
                         double timeWeight,
                         double costWeight) {
    switch (mode) {
        case RoutingMode::SHORTEST_DISTANCE:
            return edge.distance;
        case RoutingMode::FASTEST_TIME:
            return edge.time;
        case RoutingMode::CHEAPEST_COST:
            return edge.cost;
        case RoutingMode::CUSTOM_WEIGHTED:
            return (distanceWeight * edge.distance) + (timeWeight * edge.time) +
                   (costWeight * edge.cost);
        default:
            return edge.distance;
    }
}

PathResult runDijkstra(const Graph& graph,
                       const std::string& source,
                       const std::string& destination,
                       RoutingMode mode,
                       const ConstraintOptions& constraints,
                       double distanceWeight,
                       double timeWeight,
                       double costWeight) {
    PathResult result;

    if (!graph.hasNode(source) || !graph.hasNode(destination)) {
        return result;
    }

    std::priority_queue<QueueState,
                        std::vector<QueueState>,
                        std::greater<QueueState> >
        minHeap;

    std::unordered_map<std::string, double> dist;
    std::unordered_map<std::string, std::string> parent;
    std::unordered_map<std::string, std::string> parentTransport;

    const std::vector<std::string> allNodes = graph.getAllNodes();
    for (std::size_t i = 0; i < allNodes.size(); ++i) {
        dist[allNodes[i]] = std::numeric_limits<double>::infinity();
    }

    const std::chrono::high_resolution_clock::time_point startTime =
        std::chrono::high_resolution_clock::now();

    dist[source] = 0.0;
    minHeap.push(QueueState(0.0, source));

    while (!minHeap.empty()) {
        const QueueState current = minHeap.top();
        minHeap.pop();

        const double currentDistance = current.first;
        const std::string& currentNode = current.second;

        if (currentDistance > dist[currentNode]) {
            continue;
        }

        if (currentNode == destination) {
            break;
        }

        const std::vector<Edge>& neighbors = graph.getNeighbors(currentNode);
        for (std::size_t i = 0; i < neighbors.size(); ++i) {
            const Edge& edge = neighbors[i];

            if (isBlockedByConstraints(edge, destination, constraints)) {
                continue;
            }

            const double edgeWeight = computeEdgeWeight(
                edge, mode, distanceWeight, timeWeight, costWeight);
            const double candidateDistance = currentDistance + edgeWeight;

            if (candidateDistance < dist[edge.to]) {
                dist[edge.to] = candidateDistance;
                parent[edge.to] = currentNode;
                parentTransport[edge.to] = edge.transportType;
                minHeap.push(QueueState(candidateDistance, edge.to));
            }
        }
    }

    const std::chrono::high_resolution_clock::time_point endTime =
        std::chrono::high_resolution_clock::now();
    result.executionMicroseconds =
        std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime)
            .count();

    if (dist[destination] == std::numeric_limits<double>::infinity()) {
        return result;
    }

    result.found = true;
    result.optimizedWeight = dist[destination];

    std::vector<std::string> reversedPath;
    std::vector<std::string> reversedTransports;
    std::string currentNode = destination;

    while (currentNode != source) {
        reversedPath.push_back(currentNode);
        reversedTransports.push_back(parentTransport[currentNode]);
        currentNode = parent[currentNode];
    }
    reversedPath.push_back(source);

    for (std::vector<std::string>::reverse_iterator it = reversedPath.rbegin();
         it != reversedPath.rend();
         ++it) {
        result.path.push_back(*it);
    }

    for (std::vector<std::string>::reverse_iterator it =
             reversedTransports.rbegin();
         it != reversedTransports.rend();
         ++it) {
        result.transportSequence.push_back(*it);
    }

    accumulatePathTotals(graph, result);

    return result;
}
