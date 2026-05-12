#include <bits/stdc++.h>
using namespace std;
using namespace std::chrono;

class Graph
{

public:
    unordered_map<int, unordered_set<int>> adjList;
    unordered_map<int, int> colors;
    long long recoloring = 0;
    void addVertex(int u)
    {
        if (adjList.count(u))
        {
            // cout<<"Vertex already exits --"<<endl;
            return;
        }
        adjList[u] = unordered_set<int>();
    }

    void addEdge(int u, int v)
    {
        if (!adjList.count(u))
            addVertex(u);
        if (!adjList.count(v))
            addVertex(v);
        // cout<<"u,v is inserted :"<<u<<" "<<v<<endl;
        adjList[u].insert(v);
        adjList[v].insert(u);
    }

    void removeVertex(int u)
    {
        if (!adjList.count(u))
        {
            cout << "Vertex not present -- " << endl;
            return;
        }
        for (int v : adjList[u])
        {
            adjList[v].erase(u);
        }
        adjList.erase(u);
        colors.erase(u);
    }

    void removeEdge(int u, int v)
    {
        if (!adjList.count(u) || !adjList.count(v))
        {
            cout << "One of the Vertex is not present -- " << endl;
            return;
        }
        adjList[u].erase(v);
        adjList[v].erase(u);
    }

    void printGraph()
    {
        for (auto it : adjList)
        {
            cout << it.first << "-->";
            for (int vertices : adjList[it.first])
                cout << vertices << ",";
            cout << "color-->" << getColor(it.first);
            cout << endl;
        }
    }

    void setColor(int u, int col)
    {
        if (colors.count(u) && col != -1)
        {
            recoloring++;
        }
        colors[u] = col;
        return;
    }

    int getColor(int u)
    {
        if (colors.count(u))
            return colors[u];
        else
            // cout<<"No color for this vertex--"<<endl;
            return -1;
    }
    int noOfColors()
    {
        unordered_set<int> no_of_colors;
        for (auto [u, color] : colors)
        {
            if (color != -1)
                no_of_colors.insert(color);
        }
        return no_of_colors.size();
    }
    bool getVertex(int u)
    {
        if (adjList.count(u))
            return true;
        else
            return false;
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

void Recolor(Graph &g, const std::unordered_set<int> &verticesToRecolor, int colorOffset)
{
    if (verticesToRecolor.empty())
    {
        return;
    }

    // Step 1: Calculate the degree of each vertex *within the subgraph*.
    std::vector<std::pair<int, int>> vertexDegrees;
    for (int u : verticesToRecolor)
    {
        int degree = 0;
        for (int v : g.adjList.at(u))
        {
            // Only count edges to other vertices within the set to be recolored.
            if (verticesToRecolor.count(v))
            {
                degree++;
            }
        }
        vertexDegrees.push_back({u, degree});
    }

    // Step 2: Sort vertices in descending order of their degree.
    std::sort(vertexDegrees.begin(), vertexDegrees.end(),
              [](const std::pair<int, int> &a, const std::pair<int, int> &b)
              {
                  return a.second > b.second;
              });

    // The maximum number of distinct colors needed is bounded by the subgraph size.
    size_t maxLocalColors = verticesToRecolor.size();
    // Invalidate old colors to prepare for new assignments.
    for (const auto &pair : vertexDegrees)
    {
        g.setColor(pair.first, -1); // Mark as uncolored.
    }

    // Step 3: Color the vertices in the sorted order.
    for (const auto &pair : vertexDegrees)
    {
        int u = pair.first;
        std::vector<bool> unavailableLocalColors(maxLocalColors, false);

        // Check colors of already-colored neighbors within the subgraph.
        for (int v : g.adjList.at(u))
        {
            if (verticesToRecolor.count(v))
            {
                int neighborColor = g.getColor(v);
                if (neighborColor != -1)
                {
                    int localColor = neighborColor - (colorOffset + 1);
                    if (localColor >= 0 && localColor < maxLocalColors)
                    {
                        unavailableLocalColors[localColor] = true;
                    }
                }
            }
        }
        // Find the smallest available local color.
        int newLocalColor = 0;
        while (newLocalColor < maxLocalColors && unavailableLocalColors[newLocalColor])
        {
            newLocalColor++;
        }

        // Assign the new global color.
        g.setColor(u, colorOffset + 1 + newLocalColor);
        // cout << "Vertex " << u << " colored with global color: " << g.getColor(u) << endl;
    }
}

struct Bucket
{
    unordered_set<int> vertices;
    bool isfull;
    int capacity;
    int offset;
};

class BigBucket
{
public:
    vector<Bucket> buckets;
    int s, d, N;
    int C;
    Graph g;
    BigBucket(int N, unsigned int d, Graph &g1)
    {
        g = g1;
        this->d = d;
        this->N = N;
        s = pow(N, 1.0 / d) + 1;
        // cout << "s ==" << s << endl;
        buckets = vector<Bucket>(d);
        int capacity = s, offset = N;
        for (int i = 0; i < d; i++)
        {
            buckets[i].isfull = false;
            buckets[i].offset = offset;
            offset += capacity;
            buckets[i].capacity = capacity;
            capacity = capacity * s;
        }
    }

    void Reset()
    {

        unordered_set<int> allVertices;
        for (auto it : g.colors)
        {
            // cout<<"v:"<<it.first<<"color : "<<it.second<<endl;
            allVertices.insert(it.first);
        }
        // cout<<"before clearing :"<<g.noOfColors()<<endl;
        N = allVertices.size();
        // cout << "Resetting the buckets" << N << endl;
        //  d = log2(N) + 1;
        s = pow(N, 1.0 / d) + 1;
        Recolor(g, allVertices, 0);
        buckets = vector<Bucket>(d);
        int capacity = s, offset = N;
        for (int i = 0; i < d; i++)
        {
            buckets[i].isfull = false;
            buckets[i].offset = offset;
            offset += capacity;
            buckets[i].capacity = capacity;
            capacity = capacity * s;
        }
    }

    int assigncolor(int u, const unordered_set<int> &us)
    {
        unordered_set<int> used; // colors used by neighbors in `us`
        for (int v : us)
        {
            if (g.adjList[u].count(v))
            { // v is neighbor of u
                int c = g.getColor(v);
                // if (c > N)
                used.insert(c - N);
            }
        }

        int color = 1;
        while (color <= s && used.count(color))
            ++color;
        return color;
    }

    void promote(int i)
    {

        buckets[i + 1].vertices.insert(buckets[i].vertices.begin(), buckets[i].vertices.end());
        buckets[i].isfull = false;
        buckets[i].vertices.clear();
        Recolor(g, buckets[i + 1].vertices, buckets[i + 1].offset);
        int n = buckets[i].capacity;
        int m = buckets[i + 1].vertices.size();
        int o = buckets[i + 1].capacity;
        if (o - m < n)
        {
            if (i + 1 == (d - 1))
                Reset();
            // Reset();
            else
                promote(i + 1);
        }
        return;
    }

    void insertVertex(int u)
    {
        g.addVertex(u);
        int col = assigncolor(u, buckets[0].vertices);
        g.setColor(u, N + col);
        // //cout<<"#"<<u<<"*"<<buckets[0][i].offset+1<<endl;
        buckets[0].vertices.insert(u);
        if (buckets[0].vertices.size() == buckets[0].capacity)
        {
            promote(0); //  make sure i != d-1;
        }
    }

    void insertEdge(int u, int v)
    {
        if (!g.getVertex(u) || !g.getVertex(v))
        {
            g.addEdge(u, v);
            if (g.getColor(u) == -1)
                insertVertex(u);
            if (g.getColor(v) == -1)
            {
                insertVertex(v);
            }

            return;
        }
        g.addEdge(u, v);
        if (g.getColor(u) != g.getColor(v))
        {
            return;
        }
        int color = g.getColor(u);
        if (color <= N)
        {
            insertVertex(u);
            return;
        }
        else
        {
            for (int i = 0; i < d; i++)
            {
                if (buckets[i].vertices.find(u) != buckets[i].vertices.end())
                {
                    buckets[i].vertices.erase(u);
                    if (buckets[i].vertices.empty())
                        buckets[i].isfull = false;
                    insertVertex(u);
                    return;
                }
            }
        }
    }

    void deleteVertex(int u)
    {
        int color = g.getColor(u);
        g.removeVertex(u);
        if (color <= N)
        {
            return;
        }
        else
        {
            for (int i = 0; i < d; i++)
            {
                if (buckets[i].vertices.find(u) != buckets[i].vertices.end())
                {
                    buckets[i].vertices.erase(u);
                    if (buckets[i].vertices.empty())
                        buckets[i].isfull = false;
                    return;
                }
            }
        }
    }

    void deleteEdge(int u, int v)
    {
        g.removeEdge(u, v);
    }

    int noofColors()
    {
        return g.noOfColors();
    }
    int Recolors()
    {
        return g.recoloring;
    }
};

int main(int argc, char *argv[])
{
    if (argc < 2) {
        cerr << "Usage: run_BigBucket.exe <graph_file.col> [d_parameter]\n";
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
        // Output for Experiment 5 (d,max_colors_used,average_recolorings,total_runtime_ms)
        double avg_recolorings = (order.size() > 0) ? static_cast<double>(bb.Recolors()) / order.size() : 0.0;
        cout << d_val << "," << max_colors_used << "," << fixed << setprecision(4) << avg_recolorings << "," << time_ms << "\n";
    } else {
        // Output for Experiments 1-4 (graph,algo,vertices,edges,colors,recolors,time,valid)
        // Extract graph name
        size_t sl = graph_filename.find_last_of("/\\");
        string fname = (sl == string::npos) ? graph_filename : graph_filename.substr(sl+1);
        size_t dot = fname.rfind('.');
        string gd_name = (dot == string::npos) ? fname : fname.substr(0, dot);

        cout << gd_name << ",BigBucket," << num_vertices << "," << order.size() << ","
             << bb.noofColors() << "," << bb.Recolors() << ","
             << time_ms << "," << (bb.g.verifyColoring() ? "YES" : "NO") << "\n";
    }

    return 0;
}



