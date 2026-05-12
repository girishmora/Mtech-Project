#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <chrono>
#include <random>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <cmath>
#include <iomanip>

using namespace std;
using namespace std::chrono;

// ─────────────────────────────────────────────
//  Graph Class (Matches your standard format)
// ─────────────────────────────────────────────
class Graph {
public:
    unordered_map<int, unordered_set<int>> adjList;
    unordered_map<int, int> colors;
    long long recoloring = 0;
    
    void addVertex(int u) {
        if (adjList.count(u)) return;
        adjList[u] = unordered_set<int>();
    }

    void addEdge(int u, int v) {
        if (!adjList.count(u)) addVertex(u);
        if (!adjList.count(v)) addVertex(v);
        adjList[u].insert(v);
        adjList[v].insert(u);
    }

    void removeVertex(int u) {
        if (!adjList.count(u)) return;
        for (int v : adjList[u]) adjList[v].erase(u);
        adjList.erase(u);
        colors.erase(u);
    }

    void removeEdge(int u, int v) {
        if (!adjList.count(u) || !adjList.count(v)) return;
        adjList[u].erase(v);
        adjList[v].erase(u);
    }

    void setColor(int u, int col) {
        if (colors.count(u) && col != -1 && colors[u] != col) {
            recoloring++;
        }
        colors[u] = col;
    }

    int getColor(int u) {
        if (colors.count(u)) return colors[u];
        else return -1;
    }
    
    int noOfColors() {
        unordered_set<int> no_of_colors;
        for (auto [u, color] : colors) {
            if (color != -1) no_of_colors.insert(color);
        }
        return no_of_colors.size();
    }

    bool verifyColoring() {
        for(auto it : adjList) {
            int u = it.first;
            int cu = getColor(u);
            if (cu == -1) return false;
            for(int v : adjList[u]) {
                if (getColor(v) == cu) return false;
            }
        }
        return true;
    }
};

// ─────────────────────────────────────────────
//  Static Greedy (Dynamic Simulation)
// ─────────────────────────────────────────────
class StaticGreedy {
public:
    Graph g;

    void insertEdge(int u, int v) {
        g.addEdge(u, v);
        recomputeAll();
    }

    void deleteEdge(int u, int v) {
        g.removeEdge(u, v);
        recomputeAll();
    }

    void deleteVertex(int u) {
        g.adjList.erase(u);
        g.colors.erase(u);
        for (auto& pair : g.adjList) {
            pair.second.erase(u);
        }
        recomputeAll();
    }

private:
    void recomputeAll() {
        // 1. Sort all known vertices by degree descending
        vector<pair<int, int>> degs;
        for (const auto& pair : g.adjList) {
            degs.push_back({pair.first, pair.second.size()});
        }
        sort(degs.begin(), degs.end(), [](const pair<int,int>& a, const pair<int,int>& b){
            return a.second > b.second; // descending
        });

        // 2. Greedily assign colors into a temporary map
        unordered_map<int, int> newColors;
        int max_c = degs.size();
        for (const auto& p : degs) {
            int curr_u = p.first;
            vector<bool> used(max_c, false);
            for (int nbr : g.adjList[curr_u]) {
                if (newColors.count(nbr)) {
                    int c = newColors[nbr];
                    if (c >= 0 && c < max_c) used[c] = true;
                }
            }
            int c = 0;
            while (c < max_c && used[c]) c++;
            newColors[curr_u] = c;
        }

        // 3. Apply new colors back to the Graph
        for (const auto& p : newColors) {
            g.setColor(p.first, p.second);
        }
    }
};

// ─────────────────────────────────────────────
//  Main Execution Engine
// ─────────────────────────────────────────────
int main(int argc, char *argv[]) {
    if (argc < 2) {
        cerr << "Usage: run_StaticGreedy.exe <graph_file.col> [d_parameter]\n";
        return 1;
    }
    
    string graph_filename = argv[1];
    ifstream infile(graph_filename);
    if (!infile.is_open()) {
        cerr << "Error: Could not open graph file " << graph_filename << endl;
        return 1;
    }

    string line;
    int num_vertices = 0;
    int num_edges = 0;
    vector<pair<int, int>> edges;

    while (getline(infile, line)) {
        if (line.empty() || line[0] == 'c') continue;
        stringstream ss(line);
        char type;
        if (line[0] == 'p') {
            string problem_type;
            ss >> type >> problem_type >> num_vertices >> num_edges;
        } else if (line[0] == 'e') {
            int u, v;
            ss >> type >> u >> v;
            edges.push_back({u, v});
        }
    }
    infile.close();

    // Determine Mode
    // StaticGreedy doesn't strictly use 'd', but we process it so the powershell script 
    // can loop over Experiment 5 identically across all algorithms.
    bool is_param_mode = (argc >= 3);
    int d_val = is_param_mode ? stoi(argv[2]) : max(2, (int)(log2(num_vertices) + 1));

    vector<pair<int,int>> order = edges;
    mt19937 rng(42);
    shuffle(order.begin(), order.end(), rng);

    StaticGreedy sg;
    int max_colors_used = 0;

    auto t0 = high_resolution_clock::now();

    for (const auto& edge : order) {
        sg.insertEdge(edge.first, edge.second);
        int current_colors = sg.g.noOfColors();
        if (current_colors > max_colors_used) {
            max_colors_used = current_colors;
        }
    }

    auto t1 = high_resolution_clock::now();
    double time_ms = duration<double,milli>(t1-t0).count();

    if (is_param_mode) {
        // Exp 5 Output
        double avg_recolorings = (order.size() > 0) ? static_cast<double>(sg.g.recoloring) / order.size() : 0.0;
        cout << d_val << "," << max_colors_used << "," << fixed << setprecision(4) << avg_recolorings << "," << time_ms << "\n";
    } else {
        // Exp 1-4 Output
        size_t sl = graph_filename.find_last_of("/\\");
        string fname = (sl == string::npos) ? graph_filename : graph_filename.substr(sl+1);
        size_t dot = fname.rfind('.');
        string gd_name = (dot == string::npos) ? fname : fname.substr(0, dot);

        cout << gd_name << ",StaticGreedy," << num_vertices << "," << order.size() << ","
             << sg.g.noOfColors() << "," << sg.g.recoloring << ","
             << time_ms << "," << (sg.g.verifyColoring() ? "YES" : "NO") << "\n";
    }

    return 0;
}
