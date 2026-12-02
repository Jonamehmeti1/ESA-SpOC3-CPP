#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

using namespace std;
namespace fs = std::filesystem;

struct Graph {
    vector<unordered_set<int>> adj;
    size_t edges = 0;
};

Graph readGraph(const string& path) {
    ifstream input(path);
    if (!input) {
        throw runtime_error("Cannot open graph: " + path);
    }

    vector<pair<int, int>> edges;
    int from, to;
    int maxVertex = -1;

    // Each line in the ESA graph file contains an edge: u v.
    while (input >> from >> to) {
        if (from < 0 || to < 0 || from == to) {
            throw runtime_error("Invalid input edge");
        }

        edges.push_back({ from, to });
        maxVertex = max(maxVertex, max(from, to));
    }

    if (maxVertex < 0) {
        throw runtime_error("Graph is empty");
    }

    Graph graph;
    graph.adj.resize(maxVertex + 1);

    for (auto [fromVertex, toVertex] : edges) {
        if (graph.adj[fromVertex].insert(toVertex).second) {
            graph.adj[toVertex].insert(fromVertex);
            ++graph.edges;
        }
    }

    return graph;
}

// Calculate the width for each possible torso size.
// When removing a vertex, connect its remaining neighbors.
vector<int> suffixWidths(const Graph& graph, const vector<int>& order) {
    const int vertexCount = static_cast<int>(graph.adj.size());
    if (static_cast<int>(order.size()) != vertexCount) {
        throw runtime_error("Incorrect permutation length");
    }

    vector<unsigned char> seen(vertexCount, 0);
    vector<unsigned char> active(vertexCount, 1);

    for (int vertex : order) {
        if (vertex < 0 || vertex >= vertexCount || seen[vertex]) {
            throw runtime_error("Invalid vertex permutation");
        }
        seen[vertex] = 1;
    }

    auto adjacency = graph.adj;
    vector<int> eliminationDegrees(vertexCount);

    for (int i = 0; i < vertexCount; ++i) {
        int vertex = order[i];
        vector<int> neighbors;
        neighbors.reserve(adjacency[vertex].size());

        for (int neighbor : adjacency[vertex]) {
            if (active[neighbor]) {
                neighbors.push_back(neighbor);
            }
        }

        eliminationDegrees[i] = static_cast<int>(neighbors.size());

        for (size_t a = 0; a < neighbors.size(); ++a) {
            int first = neighbors[a];
            for (size_t b = a + 1; b < neighbors.size(); ++b) {
                int second = neighbors[b];
                if (adjacency[first].insert(second).second) {
                    adjacency[second].insert(first);
                }
            }
            adjacency[first].erase(vertex);
        }

        active[vertex] = 0;
        adjacency[vertex].clear();
    }

    vector<int> widths(vertexCount);
    for (int i = vertexCount - 1; i >= 0; --i) {
        widths[i] = max(eliminationDegrees[i],
            i + 1 < vertexCount ? widths[i + 1] : 0);
    }
    return widths;
}

// Build an elimination order using the current minimum degree.
// Random selection helps explore different valid orderings.
vector<int> minimumDegreeOrder(const Graph& graph, mt19937& rng, int slack) {
    const int vertexCount = static_cast<int>(graph.adj.size());
    auto adjacency = graph.adj;
    vector<unsigned char> active(vertexCount, 1);
    vector<int> order;
    order.reserve(vertexCount);

    for (int step = 0; step < vertexCount; ++step) {
        int minDegree = numeric_limits<int>::max();
        vector<int> candidates;

        for (int vertex = 0; vertex < vertexCount; ++vertex) {
            if (active[vertex]) {
                minDegree = min(minDegree,
                    static_cast<int>(adjacency[vertex].size()));
            }
        }

        for (int vertex = 0; vertex < vertexCount; ++vertex) {
            if (active[vertex] &&
                static_cast<int>(adjacency[vertex].size()) <= minDegree + slack) {
                candidates.push_back(vertex);
            }
        }

        uniform_int_distribution<size_t> distribution(0, candidates.size() - 1);
        int vertex = candidates[distribution(rng)];
        order.push_back(vertex);

        vector<int> neighbors(adjacency[vertex].begin(), adjacency[vertex].end());
        for (size_t a = 0; a < neighbors.size(); ++a) {
            int first = neighbors[a];
            for (size_t b = a + 1; b < neighbors.size(); ++b) {
                int second = neighbors[b];
                if (adjacency[first].insert(second).second) {
                    adjacency[second].insert(first);
                }
            }
            adjacency[first].erase(vertex);
        }

        adjacency[vertex].clear();
        active[vertex] = 0;
    }

    return order;
}

struct OrderResult {
    string name;
    vector<int> permutation;
    vector<int> widths;
    double seconds = 0;
};

struct Point {
    size_t ordering;
    int t;
    int width;
};

bool dominates(const Point& first, const Point& second) {
    return first.t <= second.t && first.width <= second.width &&
        (first.t < second.t || first.width < second.width);
}

vector<Point> paretoFront(const vector<OrderResult>& orders,
    size_t firstOrdering, size_t lastOrdering) {
    vector<Point> front;
    const int vertexCount = static_cast<int>(orders.at(0).permutation.size());

    // Keep the lowest width for each threshold, then remove dominated points.
    for (int threshold = 0; threshold < vertexCount; ++threshold) {
        int minWidth = numeric_limits<int>::max();
        size_t bestOrdering = firstOrdering;

        for (size_t k = firstOrdering; k < lastOrdering; ++k) {
            if (orders[k].widths[threshold] < minWidth) {
                minWidth = orders[k].widths[threshold];
                bestOrdering = k;
            }
        }

        Point candidate{ bestOrdering, threshold, minWidth };
        bool rejected = false;

        for (const auto& existing : front) {
            if (existing.width <= candidate.width) {
                rejected = true;
                break;
            }
        }

        if (!rejected) {
            front.push_back(candidate);
        }
    }

    return front;
}

vector<Point> evenlySample(const vector<Point>& front, size_t limit) {
    if (front.size() <= limit) {
        return front;
    }

    vector<Point> selected;
    for (size_t i = 0; i < limit; ++i) {
        size_t index = i * (front.size() - 1) / (limit - 1);
        selected.push_back(front[index]);
    }
    return selected;
}

void writeJSON(const string& path, const string& problem,
    const vector<OrderResult>& orders, const vector<Point>& selected) {
    fs::path parent = fs::path(path).parent_path();
    if (!parent.empty()) {
        fs::create_directories(parent);
    }

    ofstream output(path);
    if (!output) {
        throw runtime_error("Cannot write " + path);
    }

    output << "[\n  {\n    \"decisionVector\": [\n";
    for (size_t i = 0; i < selected.size(); ++i) {
        const Point& solution = selected[i];
        const vector<int>& permutation = orders[solution.ordering].permutation;

        output << "      [";
        for (int vertex : permutation) {
            output << vertex << ", ";
        }
        output << solution.t << "]" << (i + 1 < selected.size() ? "," : "") << "\n";
    }

    output << "    ],\n    \"problem\": \"" << problem << "\",\n"
        << "    \"challenge\": \"spoc-3-torso-decompositions\"\n  }\n]\n";
}

void writeReport(const string& path, const vector<OrderResult>& orders,
    const vector<Point>& baseline, const vector<Point>& improvedFront) {
    fs::path parent = fs::path(path).parent_path();
    if (!parent.empty()) {
        fs::create_directories(parent);
    }

    ofstream output(path);
    if (!output) {
        throw runtime_error("Cannot write report " + path);
    }

    output << "group,ordering,threshold,torso_size,torso_width\n";
    const int vertexCount = static_cast<int>(orders[0].permutation.size());

    for (const auto& solution : baseline) {
        output << "baseline," << orders[solution.ordering].name << ','
            << solution.t << ',' << vertexCount - solution.t << ','
            << solution.width << '\n';
    }

    for (const auto& solution : improvedFront) {
        output << "improved," << orders[solution.ordering].name << ','
            << solution.t << ',' << vertexCount - solution.t << ','
            << solution.width << '\n';
    }
}

int main(int argc, char** argv) {
    try {
        if (argc < 4) {
            cerr << "Usage: ESA-SpOC3-CPP <graph.gr> "
                << "<small-graph|medium-graph|large-graph> "
                << "<output.json> [seed=42] [greedy_runs=3]\n";
            return 1;
        }

        string graphPath = argv[1];
        string problem = argv[2];
        string outputPath = argv[3];

        if (problem != "small-graph" && problem != "medium-graph" &&
            problem != "large-graph") {
            throw runtime_error("Invalid ESA problem name");
        }

        unsigned seed = argc > 4 ? static_cast<unsigned>(stoul(argv[4])) : 42;
        int greedyRuns = argc > 5 ? stoi(argv[5]) : 3;
        if (greedyRuns < 1 || greedyRuns > 20) {
            throw runtime_error("greedy_runs must be between 1 and 20");
        }

        mt19937 rng(seed);
        Graph graph = readGraph(graphPath);
        int vertexCount = static_cast<int>(graph.adj.size());
        cout << "Graph vertices: " << vertexCount
            << ", edges: " << graph.edges << "\n";

        vector<OrderResult> orders;
        vector<int> originalOrder(vertexCount);
        iota(originalOrder.begin(), originalOrder.end(), 0);
        orders.push_back({ "original", originalOrder, {} });

        auto staticDegreeOrder = originalOrder;
        stable_sort(staticDegreeOrder.begin(), staticDegreeOrder.end(),
            [&](int first, int second) {
                return graph.adj[first].size() < graph.adj[second].size();
            });
        orders.push_back({ "static-degree", move(staticDegreeOrder), {} });

        const size_t baselineCount = orders.size();
        for (int i = 0; i < greedyRuns; ++i) {
            cout << "Generating minimum-degree ordering "
                << i + 1 << "/" << greedyRuns << "..." << flush;

            auto start = chrono::steady_clock::now();
            auto permutation = minimumDegreeOrder(graph, rng, i == 0 ? 0 : 1);
            double seconds = chrono::duration<double>(
                chrono::steady_clock::now() - start).count();

            cout << " done (" << fixed << setprecision(2) << seconds << "s)\n";
            orders.push_back({ "dynamic-min-degree-" + to_string(i + 1),
                              move(permutation), {} });
        }

        for (auto& result : orders) {
            cout << "Evaluating " << result.name << "..." << flush;
            auto start = chrono::steady_clock::now();

            result.widths = suffixWidths(graph, result.permutation);
            result.seconds = chrono::duration<double>(
                chrono::steady_clock::now() - start).count();

            cout << " done (" << fixed << setprecision(2)
                << result.seconds << "s)\n";
        }

        auto baseline = paretoFront(orders, 0, baselineCount);
        auto improvedFront = paretoFront(orders, 0, orders.size());
        auto selected = evenlySample(improvedFront, 20);

        writeJSON(outputPath, problem, orders, selected);

        // Save one comparison file per graph instead of overwriting comparison.csv.
        fs::path reportPath = fs::path(outputPath).parent_path()
            / (problem + "_comparison.csv");
        writeReport(reportPath.string(), orders, baseline, improvedFront);

        cout << "Baseline Pareto points: " << baseline.size() << "\n";
        cout << "Improved Pareto points: " << improvedFront.size() << "\n";
        cout << "Solutions generated: " << selected.size() << "\n";
        cout << "Output file: " << outputPath << "\n";
        cout << "Comparison file: " << reportPath.string() << "\n";
        cout << "Selected solutions:\n";

        for (const auto& solution : selected) {
            cout << "  size=" << vertexCount - solution.t
                << " width=" << solution.width
                << " from " << orders[solution.ordering].name << "\n";
        }

        cout << "Note: widths are calculated from the published description; "
            << "official ESA scoring has not been confirmed.\n";
        return 0;
    }
    catch (const exception& error) {
        cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
