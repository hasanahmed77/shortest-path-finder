#include "graph.h"

#include <algorithm>
#include <cctype>
#include <fstream>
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

std::string toLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), ::tolower);
    return value;
}

std::string toUpper(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), ::toupper);
    return value;
}

std::string normalizeNodeName(std::string value) {
    trimInPlace(value);
    return toLower(value);
}

std::string normalizeTransportType(std::string value) {
    trimInPlace(value);
    return toUpper(value);
}

std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream stream(line);
    std::string part;

    while (std::getline(stream, part, ',')) {
        trimInPlace(part);
        parts.push_back(part);
    }

    return parts;
}

}  // namespace

bool Graph::loadFromFile(const std::string& filename, std::string& errorMessage) {
    adjacencyList.clear();
    normalizedNodeNames.clear();

    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        errorMessage = "Could not open file: " + filename;
        return false;
    }

    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line)) {
        ++lineNumber;
        trimInPlace(line);
        const std::string& cleanedLine = line;

        if (cleanedLine.empty() || cleanedLine[0] == '#') {
            continue;
        }

        std::vector<std::string> fields = splitCsvLine(cleanedLine);
        if (fields.size() != 6) {
            std::ostringstream message;
            message << "Invalid format on line " << lineNumber
                    << ". Expected 6 comma-separated values.";
            errorMessage = message.str();
            adjacencyList.clear();
            return false;
        }

        try {
            const std::string& from = fields[0];
            const std::string& to = fields[1];
            const std::string& transportType = fields[2];
            double distance = std::stod(fields[3]);
            double time = std::stod(fields[4]);
            double cost = std::stod(fields[5]);

            addEdge(from, to, transportType, distance, time, cost);
        } catch (const std::exception&) {
            std::ostringstream message;
            message << "Invalid numeric value on line " << lineNumber << ".";
            errorMessage = message.str();
            adjacencyList.clear();
            return false;
        }
    }

    if (adjacencyList.empty()) {
        errorMessage = "The map file does not contain any valid connections.";
        return false;
    }

    errorMessage.clear();
    return true;
}

void Graph::addEdge(const std::string& from,
                    const std::string& to,
                    const std::string& transportType,
                    double distance,
                    double time,
                    double cost) {
    const std::string normalizedTransport = normalizeTransportType(transportType);
    Edge forwardEdge = {to, normalizedTransport, distance, time, cost};
    Edge reverseEdge = {from, normalizedTransport, distance, time, cost};

    adjacencyList[from].push_back(forwardEdge);
    adjacencyList[to].push_back(reverseEdge);
    normalizedNodeNames[normalizeNodeName(from)] = from;
    normalizedNodeNames[normalizeNodeName(to)] = to;
}

bool Graph::hasNode(const std::string& node) const {
    std::string resolvedNode;
    return resolveNodeName(node, resolvedNode);
}

bool Graph::resolveNodeName(const std::string& input, std::string& resolvedNode) const {
    const std::string normalizedInput = normalizeNodeName(input);
    std::unordered_map<std::string, std::string>::const_iterator it =
        normalizedNodeNames.find(normalizedInput);
    if (it == normalizedNodeNames.end()) {
        return false;
    }

    resolvedNode = it->second;
    return true;
}

std::vector<std::string> Graph::getAllNodes() const {
    std::vector<std::string> nodes;
    nodes.reserve(adjacencyList.size());

    for (std::unordered_map<std::string, std::vector<Edge> >::const_iterator it =
             adjacencyList.begin();
         it != adjacencyList.end();
         ++it) {
        nodes.push_back(it->first);
    }

    std::sort(nodes.begin(), nodes.end());
    return nodes;
}

const std::vector<Edge>& Graph::getNeighbors(const std::string& node) const {
    static const std::vector<Edge> emptyNeighbors;

    std::unordered_map<std::string, std::vector<Edge> >::const_iterator it =
        adjacencyList.find(node);
    if (it == adjacencyList.end()) {
        return emptyNeighbors;
    }

    return it->second;
}

std::size_t Graph::getNodeCount() const {
    return adjacencyList.size();
}

std::size_t Graph::getUndirectedEdgeCount() const {
    std::size_t totalDirectedEdges = 0;

    for (std::unordered_map<std::string, std::vector<Edge> >::const_iterator it =
             adjacencyList.begin();
         it != adjacencyList.end();
         ++it) {
        totalDirectedEdges += it->second.size();
    }

    return totalDirectedEdges / 2;
}

std::string routingModeToString(RoutingMode mode) {
    switch (mode) {
        case RoutingMode::SHORTEST_DISTANCE:
            return "Shortest Distance";
        case RoutingMode::FASTEST_TIME:
            return "Fastest Time";
        case RoutingMode::CHEAPEST_COST:
            return "Cheapest Cost";
        case RoutingMode::CUSTOM_WEIGHTED:
            return "Custom Weighted";
        default:
            return "Unknown Mode";
    }
}
