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

class Graph {
public:
    unordered_map<int, unordered_set<int>> adjList;
    unordered_map<int,int>colors;
    long long recoloring =0;
    
    void addVertex(int u) {
        if(adjList.count(u)) {
          return;
        }
        adjList[u] = unordered_set<int>();
    }

    void addEdge(int u,int v) {
        if(!adjList.count(u)) addVertex(u);
        if(!adjList.count(v)) addVertex(v);
        if(u == v) return;
        adjList[u].insert(v);
        adjList[v].insert(u);
    }

    void removeVertex(int u) {
        if(!adjList.count(u)) return;
        for(int v :adjList[u]) {
            adjList[v].erase(u);
        }
        adjList.erase(u);
        colors.erase(u);
    }

    void removeEdge(int u,int v) {
        if(!adjList.count(u) || !adjList.count(v)) return;
        adjList[u].erase(v);
        adjList[v].erase(u);        
    }

    void setColor(int u,int col) {
        if(colors.count(u) && col != -1) {
            recoloring++;
        }
        colors[u] = col;
        return;
    }

    int getColor(int u) {
        if(colors.count(u)) return colors[u];
        else return -1; 
    }
    
    int noOfColors() {
        unordered_set<int>no_of_colors;
        for(auto [u,color]:colors) {
            if(color != -1) no_of_colors.insert(color);
        }
        return no_of_colors.size();
    }
    
    bool getVertex(int u) {
        if(adjList.count(u)) return true;
        else return false;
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

void Recolor(Graph &g, const std::unordered_set<int>& verticesToRecolor, int colorOffset) {
    if (verticesToRecolor.empty()) {
        return;
    }

    std::vector<std::pair<int, int>> vertexDegrees;
    for (int u : verticesToRecolor) {
        int degree = 0;
        for (int v : g.adjList.at(u)) {
            if (verticesToRecolor.count(v)) {
                degree++;
            }
        }
        vertexDegrees.push_back({u, degree});
    }

    std::sort(vertexDegrees.begin(), vertexDegrees.end(),
        [](const std::pair<int, int>& a, const std::pair<int, int>& b) {
            return a.second > b.second;
        });

    size_t maxLocalColors = verticesToRecolor.size();
    for (const auto& pair : vertexDegrees) {
        g.setColor(pair.first, -1); 
    }

    for (const auto& pair : vertexDegrees) {
        int u = pair.first;
        std::vector<bool> unavailableLocalColors(maxLocalColors, false);

        for (int v : g.adjList.at(u)) {
            if (verticesToRecolor.count(v)) {
                int neighborColor = g.getColor(v);
                if (neighborColor!= -1) {
                    int localColor = neighborColor - (colorOffset + 1);
                    if (localColor >= 0 && localColor < maxLocalColors) {
                        unavailableLocalColors[localColor] = true;
                    }
                }
            }
        }
        int newLocalColor = 0;
        while (newLocalColor < maxLocalColors && unavailableLocalColors[newLocalColor]) {
            newLocalColor++;
        }

        g.setColor(u, colorOffset + 1 + newLocalColor);
    }
}

struct Bucket {
  unordered_set<int>vertices;
  bool isfull;
  int capacity;
  int offset;
};

class smallBucket {
  public:
   vector<vector<Bucket>> buckets;
   int s,d,N;
   int C;
   Graph g;
   
   smallBucket(int N,unsigned int d,Graph &g1){
     s = pow(N,1.0/d);
     this->d = d;
     this->N =N;
     buckets = vector<vector<Bucket>>(d,vector<Bucket>(s));
     int capacity =1,offset = N;
     for(int i=0;i<d;i++) {
        for(int j=0;j<s;j++) {
            buckets[i][j].isfull = false;
            buckets[i][j].offset = offset;
            offset += capacity;
            buckets[i][j].capacity = capacity;
        }
        capacity = capacity*s;
     }
   }

   void Reset() {
    unordered_set<int> allVertices;
    for(auto it :g.colors) {
        allVertices.insert(it.first);
    }
    N = allVertices.size();
    //d = log2(N)+1; // explicitly commented out by user
    s = max(1, (int)ceil(pow((double)N, 1.0 / (double)d)));
    Recolor(g, allVertices, 0);
    buckets = vector<vector<Bucket>>(d,vector<Bucket>(s));
    int capacity =1,offset = N;
    for(int i=0;i<d;i++) {
       for(int j=0;j<s;j++) {
           buckets[i][j].isfull = false;
           buckets[i][j].offset = offset;
           offset += capacity;
           buckets[i][j].capacity = capacity;
       }
       capacity = capacity*s;
    }
   }

   void promote(int i) {
        int j;
        for( j=0;j<s;j++) {
            if(!buckets[i+1][j].isfull) {
                break;
            }
        }
        for(int t = 0;t<s;t++) {
            buckets[i+1][j].vertices.insert(buckets[i][t].vertices.begin(), buckets[i][t].vertices.end());
            buckets[i][t].isfull = false;
            buckets[i][t].vertices.clear();
        }
        buckets[i+1][j].isfull = true;
        Recolor(g, buckets[i+1][j].vertices, buckets[i+1][j].offset);
        for( j=0;j<s;j++) {
            if(!buckets[i+1][j].isfull) {
                return;
            }
        }
        if(i+1 == (d-1)) Reset();
        else promote(i+1);
   }

   void insertVertex(int u) {
    g.addVertex(u);
    for(int i=0;i<s;i++) {
        if(!buckets[0][i].isfull) {
            g.setColor(u,buckets[0][i].offset+1);
            buckets[0][i].vertices.insert(u);
            buckets[0][i].isfull = true;
            break;
        }
    }
    if(buckets[0][s-1].isfull) {
       promote(0);
    }
   }

   void insertEdge(int u,int v) {
        if(!g.getVertex(u) || !g.getVertex(v)) {
            g.addEdge(u,v);
            if(g.getColor(u) == -1) insertVertex(u);
            if(g.getColor(v) == -1) insertVertex(v);
            return;
        }
        g.addEdge(u,v);
        if(g.getColor(u) != g.getColor(v)) {
         return;
        }
        int color = g.getColor(u);
        if(color <= N) {
            insertVertex(u);
            return;
        }
        else {
            for(int i=0;i<d;i++) {
                for(int j=0;j<s;j++) {
                    if(buckets[i][j].offset <color && color <= buckets[i][j].offset + buckets[i][j].capacity) {
                        buckets[i][j].vertices.erase(u);
                        if(buckets[i][j].vertices.empty())
                          buckets[i][j].isfull = false;
                        insertVertex(u);
                        return;
                    }
                }
            }
        }
   }

   void deleteVertex(int u) {
        int color = g.getColor(u);
        g.removeVertex(u);
        if(color <= N) {
            return;
        }
        else {
            for(int i=0;i<d;i++) {
                for(int j=0;j<s;j++) {
                    if(buckets[i][j].offset <color && color <= buckets[i][j].offset + buckets[i][j].capacity) {
                        buckets[i][j].vertices.erase(u);
                        if(buckets[i][j].vertices.empty())
                          buckets[i][j].isfull = false;
                        return;
                    }
                }
            }
        }
   }

   void deleteedge(int u,int v) {
     g.removeEdge(u,v);
     return;
   }
   
   int noofColors() {
    return g.noOfColors();
   }
   
   int Recolors() {
    return g.recoloring;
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
    if (argc < 2) {
        cerr << "Usage: run_SmallBucket.exe <graph_file.col> [d_parameter]\n";
        return 1;
    }
    
    string graph_filename = argv[1];
    
    // Parse the graph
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
    bool is_param_mode = false;
    int d_val = max(2, (int)(log2(num_vertices) + 1));

    // Shuffle edges (seed=42 for determinism)
    vector<pair<int,int>> order = edges;
    int seed_val = (argc >= 3) ? stoi(argv[2]) : 42; mt19937 rng(seed_val);
    shuffle(order.begin(), order.end(), rng);

    // Initialization
    Graph dummy_graph;
    smallBucket sb(num_vertices, d_val, dummy_graph);
    int max_colors_used = 0;

    auto t0 = high_resolution_clock::now();

    for (const auto& edge : order) {
        sb.insertEdge(edge.first, edge.second);
        int current_colors = sb.noofColors();
        if (current_colors > max_colors_used) {
            max_colors_used = current_colors;
        }
    }

    auto t1 = high_resolution_clock::now();
    double time_ms = duration<double,milli>(t1-t0).count();

    if (is_param_mode) {
        // Output for Experiment 5 (d,max_colors_used,average_recolorings,total_runtime_ms)
        double avg_recolorings = (order.size() > 0) ? static_cast<double>(sb.Recolors()) / order.size() : 0.0;
        cout << d_val << "," << max_colors_used << "," << fixed << setprecision(4) << avg_recolorings << "," << time_ms << "\n";
    } else {
        // Output for Experiments 1-4 (graph,algo,vertices,edges,colors,recolors,time,valid)
        // Extract graph name
        size_t sl = graph_filename.find_last_of("/\\");
        string fname = (sl == string::npos) ? graph_filename : graph_filename.substr(sl+1);
        size_t dot = fname.rfind('.');
        string gd_name = (dot == string::npos) ? fname : fname.substr(0, dot);

        cout << gd_name << ",SmallBucket," << num_vertices << "," << order.size() << ","
             << sb.noofColors() << "," << sb.Recolors() << ","
             << time_ms << "," << (sb.g.verifyColoring() ? "YES" : "NO") << "\n";
    }

    return 0;
}



