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
#include <queue>
#include <set>
#include <map>
#include <cmath>
#include <iomanip>

using namespace std;
using namespace std::chrono;

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  DINC Index & NodeData for DcOrientAlgo
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
struct DincIndex {
    unordered_map<int,int> cnt;
    set<int>               cu;
};

struct NodeData {
    int       id           = -1;
    int       insertionIdx = -1;
    int       color        = 0;
    DincIndex dinc;
};

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  DcOrientAlgo (Subroutine for Hybrid)
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
class DcOrientAlgo {
public:
    unordered_map<int, unordered_set<int>> G;
    unordered_map<int, unordered_set<int>> out_adj;
    unordered_map<int, unordered_set<int>> in_adj;
    unordered_map<int, NodeData> nodes;

    DcOrientAlgo() {}

    void addVertex(int v) {
        if (nodes.count(v)) return;
        nodes[v].id           = v;
        nodes[v].insertionIdx = nextIdx_++;
        nodes[v].color        = 0;
        G[v]       = {};
        out_adj[v] = {};
        in_adj[v]  = {};
    }

    void addEdge(int u, int v) {
        if (!nodes.count(u)) addVertex(u);
        if (!nodes.count(v)) addVertex(v);
        if (G[u].count(v)) return;
        G[u].insert(v);
        G[v].insert(u);
        dcOrientInsert(u, v);
    }

    map<int,int> getColoring() const {
        map<int,int> col;
        for (auto& [v, nd] : nodes) col[v] = nd.color;
        return col;
    }

private:
    long long recoloring_ = 0;
    int nextIdx_ = 0;

    using PQElem = pair<pair<int,int>, int>;
    using MinPQ  = priority_queue<PQElem, vector<PQElem>, greater<PQElem>>;

public:
    pair<int,int> nodePriority(int v) const {
        int deg = (int)(in_adj.at(v).size() + out_adj.at(v).size());
        int idx = nodes.at(v).insertionIdx;
        return {-deg, idx};
    }

    bool isBefore(int a, int b) const {
        return nodePriority(a) < nodePriority(b);
    }

    void dincColorIncrease(int u, int c) {
        DincIndex& I = nodes[u].dinc;
        if (I.cnt.count(c) && I.cnt[c] != 0) {
            I.cnt[c]++;
        } else {
            I.cnt[c] = 1;
        }
        I.cu.erase(c);
    }

    void dincColorIncreaseFromNode(int u, int v) {
        dincColorIncrease(u, nodes[v].color);
    }

    void dincColorDecrease(int u, int v) {
        DincIndex& I  = nodes[u].dinc;
        int c         = nodes[v].color;

        if (I.cnt.count(c) && I.cnt[c] > 0) I.cnt[c]--;
        if (I.cnt.count(c) && I.cnt[c] == 0) I.cnt.erase(c);
        if ((!I.cnt.count(c) || I.cnt.at(c) == 0) && c < nodes[u].color) {
            I.cu.insert(c);
        }
    }

    int collectColor(int u) {
        DincIndex& I = nodes[u].dinc;
        if (!I.cu.empty()) return *I.cu.begin();
        
        int cur = nodes[u].color;
        if (!I.cnt.count(cur) || I.cnt[cur] == 0) return -1;
        
        int indeg = (int)in_adj[u].size();
        for (int i = 0; i <= indeg; i++) {
            if (!I.cnt.count(i) || I.cnt[i] == 0) return i;
        }
        return -1;
    }

    void assignColor(int u, int Cnew) {
        for (int v : out_adj[u]) {
            dincColorDecrease(v, u);
            dincColorIncrease(v, Cnew);
        }
        if (nodes[u].color != Cnew) recoloring_++;
        nodes[u].color = Cnew;
        nodes[u].dinc.cu.clear();
    }

    void notifyColor(int u, int Cold, MinPQ& pq, set<PQElem>& inQueue) {
        int Cnew = nodes[u].color;
        for (int v : out_adj[u]) {
            auto key = make_pair(nodePriority(v), v);
            if (!inQueue.count(key)) {
                int vc = nodes[v].color;
                if (vc == Cnew || Cold < vc) {
                    inQueue.insert(key);
                    pq.push(key);
                }
            }
        }
    }

    void CAN(MinPQ& pq, set<PQElem>& inQueue) {
        while (!pq.empty()) {
            auto [pri, u] = pq.top(); pq.pop();
            inQueue.erase({pri, u});

            int Cnew = collectColor(u);
            if (Cnew == -1 || Cnew == nodes[u].color) continue;

            int Cold = nodes[u].color;
            assignColor(u, Cnew);
            notifyColor(u, Cold, pq, inQueue);
        }
    }

    void gstarAddEdge(int u, int v) {
        out_adj[u].insert(v);
        in_adj[v].insert(u);
    }
    void gstarRemoveEdge(int u, int v) {
        out_adj[u].erase(v);
        in_adj[v].erase(u);
    }
    bool gstarHasEdge(int u, int v) const {
        return out_adj.at(u).count(v) > 0;
    }

    set<int> ocgInsert(int u, int v) {
        set<int> S = {u, v};
        vector<int> uInNbrs(in_adj[u].begin(), in_adj[u].end());
        vector<int> vInNbrs(in_adj[v].begin(), in_adj[v].end());

        gstarAddEdge(u, v);

        for (int nbr : uInNbrs) {
            if (isBefore(u, nbr)) {
                gstarRemoveEdge(nbr, u);
                gstarAddEdge(u, nbr);
                dincColorIncreaseFromNode(nbr, u);
                dincColorDecrease(u, nbr);
                S.insert(nbr);
            }
        }
        for (int nbr : vInNbrs) {
            if (isBefore(v, nbr)) {
                gstarRemoveEdge(nbr, v);
                gstarAddEdge(v, nbr);
                dincColorIncreaseFromNode(nbr, v);
                dincColorDecrease(v, nbr);
                S.insert(nbr);
            }
        }
        dincColorIncreaseFromNode(v, u);
        return S;
    }

    void dcOrientInsert(int u, int v) {
        set<int> S;
        if (isBefore(u, v)) S = ocgInsert(u, v);
        else S = ocgInsert(v, u);

        MinPQ pq;
        set<PQElem> inQueue;
        for (int w : S) {
            auto key = make_pair(nodePriority(w), w);
            inQueue.insert(key);
            pq.push(key);
        }
        CAN(pq, inQueue);
    }
};

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  Graph Class
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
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
    
    bool getVertex(int u) {
        return adjList.count(u) > 0;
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

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  Hybrid Recolor Subroutine
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
void Recolor(Graph &g, const std::unordered_set<int> &verticesToRecolor, int colorOffset) {
    if (verticesToRecolor.empty()) return;

    for (int u : verticesToRecolor) g.setColor(u, -1);

    DcOrientAlgo algo;
    for (int u : verticesToRecolor) algo.addVertex(u);

    for (int u : verticesToRecolor) {
        for (int v : g.adjList.at(u)) {
            if (verticesToRecolor.count(v) && u < v) {
                algo.addEdge(u, v);
            }
        }
    }

    std::map<int, int> dcColors = algo.getColoring();
    for (const auto& pair : dcColors) {
        int u = pair.first;
        int localColor = pair.second;
        g.setColor(u, colorOffset + 1 + localColor);
    }
}

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  Bucket & BigBucket Hybrid
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
struct Bucket {
    unordered_set<int> vertices;
    bool isfull;
    int capacity;
    int offset;
};

class BigBucket {
public:
    vector<Bucket> buckets;
    int s, d, N;
    int C;
    Graph g;
    
    BigBucket(int N, unsigned int d, Graph &g1) {
        this->N = max(2, N);
        this->d = max(2, (int)d);
        s = max(2, (int)(pow(this->N, 1.0 / this->d) + 1));
        buckets = vector<Bucket>(this->d);
        int capacity = s, offset = N;
        for (int i = 0; i < this->d; i++) {
            buckets[i].isfull = false;
            buckets[i].offset = offset;
            offset += capacity;
            buckets[i].capacity = capacity;
            capacity = capacity * s;
        }
    }

    void Reset() {
        unordered_set<int> allVertices;
        for (auto it : g.colors) allVertices.insert(it.first);
        
        N = max(2, (int)allVertices.size());
        // d is not updated in BigBucket since it's a fixed parameter hierarchy
        s = max(2, (int)(pow(N, 1.0 / d) + 1));
        Recolor(g, allVertices, 0);
        buckets = vector<Bucket>(d);
        int capacity = s, offset = N;
        for (int i = 0; i < d; i++) {
            buckets[i].isfull = false;
            buckets[i].offset = offset;
            offset += capacity;
            buckets[i].capacity = capacity;
            capacity = capacity * s;
        }
    }

    int assigncolor(int u, const unordered_set<int> &us) {
        unordered_set<int> used;
        for (int v : us) {
            if (g.adjList[u].count(v)) { 
                int c = g.getColor(v);
                used.insert(c - N);
            }
        }
        int color = 1;
        while (color <= s && used.count(color)) ++color;
        return color;
    }

    void promote(int i) {
        buckets[i + 1].vertices.insert(buckets[i].vertices.begin(), buckets[i].vertices.end());
        buckets[i].isfull = false;
        buckets[i].vertices.clear();
        Recolor(g, buckets[i + 1].vertices, buckets[i + 1].offset);
        
        int n = buckets[i].capacity;
        int m = buckets[i + 1].vertices.size();
        int o = buckets[i + 1].capacity;
        if (o - m < n) {
            if (i + 1 == (d - 1)) Reset();
            else promote(i + 1);
        }
    }

    void insertVertex(int u) {
        g.addVertex(u);
        int col = assigncolor(u, buckets[0].vertices);
        g.setColor(u, N + col);
        buckets[0].vertices.insert(u);
        if (buckets[0].vertices.size() == buckets[0].capacity) {
            promote(0);
        }
    }

    void insertEdge(int u, int v) {
        if (!g.getVertex(u) || !g.getVertex(v)) {
            g.addEdge(u, v);
            if (g.getColor(u) == -1) insertVertex(u);
            if (g.getColor(v) == -1) insertVertex(v);
            return;
        }
        g.addEdge(u, v);
        if (g.getColor(u) != g.getColor(v)) return;
        
        int color = g.getColor(u);
        if (color <= N) {
            insertVertex(u);
            return;
        } else {
            for (int i = 0; i < d; i++) {
                if (buckets[i].vertices.find(u) != buckets[i].vertices.end()) {
                    buckets[i].vertices.erase(u);
                    if (buckets[i].vertices.empty()) buckets[i].isfull = false;
                    insertVertex(u);
                    return;
                }
            }
        }
    }

    void deleteVertex(int u) {
        int color = g.getColor(u);
        g.removeVertex(u);
        if (color <= N) return;
        else {
            for (int i = 0; i < d; i++) {
                if (buckets[i].vertices.find(u) != buckets[i].vertices.end()) {
                    buckets[i].vertices.erase(u);
                    if (buckets[i].vertices.empty()) buckets[i].isfull = false;
                    return;
                }
            }
        }
    }

    void deleteEdge(int u, int v) { g.removeEdge(u, v); }

    int noofColors() { return g.noOfColors(); }
    long long Recolors() { return g.recoloring; }
};

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  Main Execution Engine
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
int main(int argc, char *argv[]) {
    if (argc < 2) {
        cerr << "Usage: run_BigBucket_Hybrid.exe <graph_file.col> [d_parameter]\n";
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

    bool is_param_mode = false;
    int d_val = max(2, (int)(log2(num_vertices) + 1));

    vector<pair<int,int>> order = edges;
    int seed_val = (argc >= 3) ? stoi(argv[2]) : 42; mt19937 rng(seed_val);
    shuffle(order.begin(), order.end(), rng);

    Graph dummy_graph;
    BigBucket bb(num_vertices, d_val, dummy_graph);
    int max_colors_used = 0;

    auto t0 = high_resolution_clock::now();

    for (const auto& edge : order) {
        bb.insertEdge(edge.first, edge.second);
        int current_colors = bb.noofColors();
        if (current_colors > max_colors_used) {
            max_colors_used = current_colors;
        }
    }

    auto t1 = high_resolution_clock::now();
    double time_ms = duration<double,milli>(t1-t0).count();

    if (is_param_mode) {
        double avg_recolorings = (order.size() > 0) ? static_cast<double>(bb.Recolors()) / order.size() : 0.0;
        cout << d_val << "," << max_colors_used << "," << fixed << setprecision(4) << avg_recolorings << "," << time_ms << "\n";
    } else {
        size_t sl = graph_filename.find_last_of("/\\");
        string fname = (sl == string::npos) ? graph_filename : graph_filename.substr(sl+1);
        size_t dot = fname.rfind('.');
        string gd_name = (dot == string::npos) ? fname : fname.substr(0, dot);

        cout << gd_name << ",BigBucket_Hybrid," << num_vertices << "," << order.size() << ","
             << bb.noofColors() << "," << bb.Recolors() << ","
             << time_ms << "," << (bb.g.verifyColoring() ? "YES" : "NO") << "\n";
    }

    return 0;
}



