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

using namespace std;
using namespace std::chrono;

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  DINC Index
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
struct DincIndex {
    unordered_map<int,int> cnt;   // color â†’ count of in-neighbors with that color
    set<int>               cu;    // colors < node's color with cnt == 0
};

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  Node data
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
struct NodeData {
    int       id           = -1;  // vertex identifier
    int       insertionIdx = -1;  // monotonically increasing stamp
    int       color        = 0;   // current color
    DincIndex dinc;               // DINC index
};

// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
//  DcOrientAlgo
// â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
class DcOrientAlgo {
public:
    unordered_map<int, unordered_set<int>> G;
    unordered_map<int, unordered_set<int>> out_adj;
    unordered_map<int, unordered_set<int>> in_adj;
    unordered_map<int, NodeData> nodes;

    DcOrientAlgo() {}

    explicit DcOrientAlgo(const vector<pair<int,int>>& edges) {
        set<int> vs;
        for (auto& e : edges) { vs.insert(e.first); vs.insert(e.second); }
        for (int v : vs) addVertex(v);
        for (auto& e : edges) addEdge(e.first, e.second);
    }

    void addVertex(int v) {
        if (nodes.count(v)) return;
        nodes[v].id           = v;
        nodes[v].insertionIdx = nextIdx_++;
        nodes[v].color        = 0;
        G[v]       = {};
        out_adj[v] = {};
        in_adj[v]  = {};
    }

    void removeVertex(int v) {
        if (!nodes.count(v)) return;
        vector<int> nbrs(G[v].begin(), G[v].end());
        for (int u : nbrs) removeEdge(v, u);
        G.erase(v);
        out_adj.erase(v);
        in_adj.erase(v);
        nodes.erase(v);
    }

    void addEdge(int u, int v) {
        if (!nodes.count(u)) addVertex(u);
        if (!nodes.count(v)) addVertex(v);
        if (G[u].count(v)) return;
        G[u].insert(v);
        G[v].insert(u);
        dcOrientInsert(u, v);
    }

    void removeEdge(int u, int v) {
        if (!nodes.count(u) || !nodes.count(v)) return;
        if (!G[u].count(v)) return;
        G[u].erase(v);
        G[v].erase(u);
        dcOrientDelete(u, v);
    }

    map<int,int> getColoring() const {
        map<int,int> col;
        for (auto& [v, nd] : nodes) col[v] = nd.color;
        return col;
    }

    int noOfColors() const {
        unordered_set<int> used;
        for (auto& [v, nd] : nodes) used.insert(nd.color);
        return (int)used.size();
    }

    long long Recolors() const { return recoloring_; }

    void printState() const {
        cout << "=== DC-Orient State ===\n";
        for (auto& [v, nd] : nodes)
            cout << "  [id=" << nd.id << "] color=" << nd.color << "\n";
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

    set<int> ocgDelete(int u, int v) {
        set<int> S = {u, v};
        if (!gstarHasEdge(u, v)) swap(u, v);
        gstarRemoveEdge(u, v);

        vector<int> uOutNbrs(out_adj[u].begin(), out_adj[u].end());
        for (int nbr : uOutNbrs) {
            if (isBefore(nbr, u)) {
                gstarRemoveEdge(u, nbr);
                gstarAddEdge(nbr, u);
                dincColorIncreaseFromNode(u, nbr);
                dincColorDecrease(nbr, u);
                S.insert(nbr);
            }
        }
        vector<int> vOutNbrs(out_adj[v].begin(), out_adj[v].end());
        for (int nbr : vOutNbrs) {
            if (isBefore(nbr, v)) {
                gstarRemoveEdge(v, nbr);
                gstarAddEdge(nbr, v);
                dincColorIncreaseFromNode(v, nbr);
                dincColorDecrease(nbr, v);
                S.insert(nbr);
            }
        }
        dincColorDecrease(v, u);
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

    void dcOrientDelete(int u, int v) {
        set<int> S = ocgDelete(u, v);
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



struct GraphData { string name; int n=0, m=0; vector<pair<int,int>> edges; };

GraphData parseDIMACS(const string& path) {
    GraphData gd;
    size_t sl = path.find_last_of("/\\");
    string fname = (sl == string::npos) ? path : path.substr(sl+1);
    size_t dot = fname.rfind('.');
    gd.name = (dot == string::npos) ? fname : fname.substr(0, dot);

    ifstream f(path);
    if (!f) return gd;
    string line;
    while (getline(f, line)) {
        if (line.empty() || line[0]=='c') continue;
        if (line[0]=='p') { istringstream ss(line); string p, e; ss>>p>>e>>gd.n>>gd.m; }
        else if (line[0]=='e') {
            istringstream ss(line); char e; int u, v; ss>>e>>u>>v;
            gd.edges.push_back({u, v});
        }
    }
    return gd;
}

int main(int argc, char* argv[]) {
    // Usage: run_DcOrient.exe <graph_path> [d_parameter]
    // Note: d_parameter is ignored by DC-Orient, but allowed for script consistency
    if (argc < 2) {
        cerr << "Usage: run_DcOrient.exe <graph_path> [d_parameter]\n";
        return 1;
    }
    
    string path = argv[1];
    GraphData gd = parseDIMACS(path);
    if (gd.edges.empty()) {
        cerr << "Error: Graph empty or not found: " << path << "\n";
        return 1;
    }

    // 1. Shuffle edges for dynamic simulation (seed=42 for deterministic comparison)
    vector<pair<int,int>> order = gd.edges;
    int seed_val = (argc >= 4) ? stoi(argv[3]) : 42; mt19937 rng(seed_val);
    shuffle(order.begin(), order.end(), rng);

    // 2. Initialize Algorithm
    DcOrientAlgo algo;
    
    // 3. Time dynamic edge insertion
    auto t0 = high_resolution_clock::now();
    for (auto& [u,v] : order) {
        algo.addEdge(u, v);
    }
    auto t1 = high_resolution_clock::now();

    // 4. Verify valid coloring
    bool valid = true;
    for (auto& [u, nbrs] : algo.G) {
        int cu = algo.nodes.at(u).color;
        for (int v : nbrs) {
            if (algo.nodes.at(v).color == cu) { 
                valid = false; 
                break; 
            }
        }
        if (!valid) break;
    }

    // 5. Output single CSV row
    double time_ms = duration<double,milli>(t1-t0).count();
    
    // Output Format: graph,algorithm,vertices,edges,colors,recolorings,time_ms,valid
    cout << gd.name << ",DC-Orient," << gd.n << "," << order.size() << ","
         << algo.noOfColors() << "," << algo.Recolors() << ","
         << time_ms << "," << (valid ? "YES" : "NO") << "\n";

    return 0;
}

