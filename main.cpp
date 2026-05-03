#include "graph.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

namespace {

void trimInPlace(std::string& value) {
    value.erase(value.begin(),
                std::find_if(value.begin(), value.end(), [](unsigned char ch) {
                    return std::isspace(ch) == 0;
                }));
    value.erase(std::find_if(value.rbegin(), value.rend(), [](unsigned char ch) {
                    return std::isspace(ch) == 0;
                }).base(),
                value.end());
}

std::string normalizeTransportFilter(std::string value) {
    trimInPlace(value);
    std::transform(value.begin(), value.end(), value.begin(), ::toupper);
    return value;
}

std::vector<std::string> splitUserList(const std::string& line) {
    std::vector<std::string> values;
    std::stringstream stream(line);
    std::string item;

    while (std::getline(stream, item, ',')) {
        trimInPlace(item);
        if (!item.empty()) {
            values.push_back(item);
        }
    }

    return values;
}

void printDivider() {
    std::cout << "------------------------------------------------------------\n";
}

void printAvailableLocations(const Graph& graph) {
    const std::vector<std::string> nodes = graph.getAllNodes();
    std::cout << "Available locations:\n";

    for (std::size_t i = 0; i < nodes.size(); ++i) {
        std::cout << "  - " << nodes[i] << '\n';
    }
}

void clearInputState() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

ConstraintOptions readConstraints(const Graph& graph) {
    ConstraintOptions constraints;
    std::string line;

    std::cout << "Enter nodes to avoid (comma-separated, or press Enter for none): ";
    std::getline(std::cin, line);
    const std::vector<std::string> blockedNodes = splitUserList(line);
    for (std::size_t i = 0; i < blockedNodes.size(); ++i) {
        std::string resolvedNode;
        if (graph.resolveNodeName(blockedNodes[i], resolvedNode)) {
            constraints.avoidedNodes.insert(resolvedNode);
        } else {
            constraints.avoidedNodes.insert(blockedNodes[i]);
        }
    }

    std::cout
        << "Enter transport types to avoid (comma-separated, e.g. BUS,METRO, or "
           "press Enter for none): ";
    std::getline(std::cin, line);
    const std::vector<std::string> blockedTransports = splitUserList(line);
    for (std::size_t i = 0; i < blockedTransports.size(); ++i) {
        constraints.avoidedTransportTypes.insert(
            normalizeTransportFilter(blockedTransports[i]));
    }

    return constraints;
}

void printPathResult(const PathResult& result, RoutingMode mode) {
    if (!result.found) {
        std::cout << "No route found for mode: " << routingModeToString(mode) << "\n";
        return;
    }

    std::cout << "Mode: " << routingModeToString(mode) << '\n';
    std::cout << "Path: ";

    for (std::size_t i = 0; i < result.path.size(); ++i) {
        std::cout << result.path[i];
        if (i + 1 < result.path.size()) {
            std::cout << " -> ";
        }
    }
    std::cout << '\n';

    if (!result.transportSequence.empty()) {
        std::cout << "Transport sequence: ";
        for (std::size_t i = 0; i < result.transportSequence.size(); ++i) {
            std::cout << result.transportSequence[i];
            if (i + 1 < result.transportSequence.size()) {
                std::cout << " -> ";
            }
        }
        std::cout << '\n';
    }

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Total distance: " << result.totalDistance << '\n';
    std::cout << "Total time: " << result.totalTime << '\n';
    std::cout << "Total cost: " << result.totalCost << '\n';
    std::cout << "Optimized weight: " << result.optimizedWeight << '\n';
    std::cout << "Execution time: " << result.executionMicroseconds
              << " microseconds\n";
}

PathResult runSingleModeQuery(const Graph& graph,
                              const std::string& source,
                              const std::string& destination,
                              RoutingMode mode,
                              const ConstraintOptions& constraints) {
    if (mode == RoutingMode::CUSTOM_WEIGHTED) {
        double distanceWeight = 1.0;
        double timeWeight = 1.0;
        double costWeight = 1.0;

        std::cout << "Enter custom distance weight: ";
        if (!(std::cin >> distanceWeight)) {
            clearInputState();
            std::cout << "Invalid distance weight. Using default value 1.0.\n";
            distanceWeight = 1.0;
        }
        std::cout << "Enter custom time weight: ";
        if (!(std::cin >> timeWeight)) {
            clearInputState();
            std::cout << "Invalid time weight. Using default value 1.0.\n";
            timeWeight = 1.0;
        }
        std::cout << "Enter custom cost weight: ";
        if (!(std::cin >> costWeight)) {
            clearInputState();
            std::cout << "Invalid cost weight. Using default value 1.0.\n";
            costWeight = 1.0;
        }
        clearInputState();

        return runDijkstra(graph,
                           source,
                           destination,
                           mode,
                           constraints,
                           distanceWeight,
                           timeWeight,
                           costWeight);
    }

    return runDijkstra(graph, source, destination, mode, constraints);
}

void runComparison(const Graph& graph,
                   const std::string& source,
                   const std::string& destination,
                   const ConstraintOptions& constraints) {
    const RoutingMode modes[3] = {RoutingMode::SHORTEST_DISTANCE,
                                  RoutingMode::FASTEST_TIME,
                                  RoutingMode::CHEAPEST_COST};
    PathResult results[3];

    printDivider();
    std::cout << std::left << std::setw(22) << "Mode" << std::setw(12) << "Found"
              << std::setw(14) << "Weight" << std::setw(14) << "Time(us)"
              << '\n';
    printDivider();

    for (int i = 0; i < 3; ++i) {
        results[i] = runDijkstra(graph, source, destination, modes[i], constraints);
        const PathResult& result = results[i];

        std::cout << std::left << std::setw(22) << routingModeToString(modes[i])
                  << std::setw(12) << (result.found ? "Yes" : "No");

        if (result.found) {
            std::cout << std::setw(14) << std::fixed << std::setprecision(2)
                      << result.optimizedWeight << std::setw(14)
                      << result.executionMicroseconds;
        } else {
            std::cout << std::setw(14) << "-" << std::setw(14) << "-";
        }
        std::cout << '\n';
    }

    printDivider();

    for (int i = 0; i < 3; ++i) {
        printPathResult(results[i], modes[i]);
        printDivider();
    }
}

bool readQueryEndpoints(const Graph& graph,
                        std::string& source,
                        std::string& destination) {
    printAvailableLocations(graph);

    std::cout << "Enter source location: ";
    std::getline(std::cin, source);
    std::cout << "Enter destination location: ";
    std::getline(std::cin, destination);

    std::string resolvedSource;
    std::string resolvedDestination;
    if (!graph.resolveNodeName(source, resolvedSource) ||
        !graph.resolveNodeName(destination, resolvedDestination)) {
        std::cout << "Invalid source or destination. Please choose from the list.\n";
        return false;
    }

    source = resolvedSource;
    destination = resolvedDestination;

    return true;
}

void showMenu() {
    printDivider();
    std::cout << "Adaptive Multi-Constraint City Routing System\n";
    printDivider();
    std::cout << "1. Show city map summary\n";
    std::cout << "2. Find shortest distance route\n";
    std::cout << "3. Find fastest route\n";
    std::cout << "4. Find cheapest route\n";
    std::cout << "5. Find custom weighted route\n";
    std::cout << "6. Compare standard routing strategies\n";
    std::cout << "0. Exit\n";
    printDivider();
    std::cout << "Choose an option: ";
}

}  // namespace

int main() {
    Graph graph;
    std::string errorMessage;

    if (!graph.loadFromFile("city_map.txt", errorMessage)) {
        std::cout << "Failed to load city map. " << errorMessage << '\n';
        return 1;
    }

    std::cout << "City map loaded successfully.\n";
    std::cout << "Locations: " << graph.getNodeCount() << '\n';
    std::cout << "Connections: " << graph.getUndirectedEdgeCount() << "\n\n";

    int choice = -1;

    while (choice != 0) {
        showMenu();

        if (!(std::cin >> choice)) {
            clearInputState();
            std::cout << "Invalid input. Please enter a number.\n";
            continue;
        }
        clearInputState();

        if (choice == 1) {
            printDivider();
            std::cout << "City map summary\n";
            std::cout << "Total locations: " << graph.getNodeCount() << '\n';
            std::cout << "Total connections: " << graph.getUndirectedEdgeCount()
                      << '\n';
            printAvailableLocations(graph);
            continue;
        }

        if (choice >= 2 && choice <= 6) {
            std::string source;
            std::string destination;

            if (!readQueryEndpoints(graph, source, destination)) {
                continue;
            }

            ConstraintOptions constraints = readConstraints(graph);

            if (choice == 6) {
                runComparison(graph, source, destination, constraints);
                continue;
            }

            RoutingMode mode = RoutingMode::SHORTEST_DISTANCE;
            if (choice == 2) {
                mode = RoutingMode::SHORTEST_DISTANCE;
            } else if (choice == 3) {
                mode = RoutingMode::FASTEST_TIME;
            } else if (choice == 4) {
                mode = RoutingMode::CHEAPEST_COST;
            } else if (choice == 5) {
                mode = RoutingMode::CUSTOM_WEIGHTED;
            }

            PathResult result =
                runSingleModeQuery(graph, source, destination, mode, constraints);
            printDivider();
            printPathResult(result, mode);
            continue;
        }

        if (choice == 0) {
            std::cout << "Exiting program.\n";
        } else {
            std::cout << "Please choose a valid menu option.\n";
        }
    }

    return 0;
}
