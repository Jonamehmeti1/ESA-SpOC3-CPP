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
    ifstream in(path);
    if (!in) throw runtime_error("Cannot open graph: " + path);
    vector<pair<int,int>> edges;
    int u,v,maxId=-1;
    while (in >> u >> v) {
        if (u < 0 || v < 0 || u == v) throw runtime_error("Invalid input edge");
        edges.push_back({u,v});
        maxId = max(maxId,max(u,v));
    }
    if (maxId < 0) throw runtime_error("Graph is empty");
    Graph g;
    g.adj.resize(maxId+1);
    for (auto [a,b] : edges)
        if (g.adj[a].insert(b).second) { g.adj[b].insert(a); ++g.edges; }
    return g;
}

// Fill in the graph according to a *complete* elimination order.
// An eliminated vertex's surviving neighbours become a clique.
// outdegree[i] = degree of the ith vertex immediately before elimination.
vector<int> suffixWidths(const Graph& graph, const vector<int>& order) {
    const int n = static_cast<int>(graph.adj.size());
    if (static_cast<int>(order.size()) != n) throw runtime_error("Incorrect permutation length");
    vector<unsigned char> seen(n,0),active(n,1);
    for (int v : order) {
        if (v<0 || v>=n || seen[v]) throw runtime_error("Invalid vertex permutation");
        seen[v]=1;
    }
    auto adj = graph.adj;
    vector<int> degrees(n);
    for (int i=0;i<n;++i) {
        const int v=order[i];
        vector<int> nbrs;
        nbrs.reserve(adj[v].size());
        for (int w : adj[v]) if (active[w]) nbrs.push_back(w);
        degrees[i]=static_cast<int>(nbrs.size());
        for (size_t a=0;a<nbrs.size();++a) {
            int x=nbrs[a];
            for (size_t b=a+1;b<nbrs.size();++b) {
                int y=nbrs[b];
                if (adj[x].insert(y).second) adj[y].insert(x);
            }
            adj[x].erase(v);
        }
        active[v]=0;
        adj[v].clear();
    }
    vector<int> suffix(n);
    for (int i=n-1;i>=0;--i)
        suffix[i]=max(degrees[i],i+1<n?suffix[i+1]:0);
    return suffix;
}

// Greedy minimum-fill-degree ordering. The selected vertex is the one
// with smallest *current* degree in the filled graph, not original degree.
// Randomised tie breaks allow exploring different valid permutations.
vector<int> minimumDegreeOrder(const Graph& g, mt19937& rng, int slack) {
    const int n=static_cast<int>(g.adj.size());
    auto adj=g.adj;
    vector<unsigned char> active(n,1);
    vector<int> order;
    order.reserve(n);
    for (int step=0;step<n;++step) {
        int best=numeric_limits<int>::max();
        vector<int> candidates;
        for (int v=0;v<n;++v) if (active[v]) {
            int degree=static_cast<int>(adj[v].size());
            if (degree<best) best=degree;
        }
        for (int v=0;v<n;++v)
            if (active[v] && static_cast<int>(adj[v].size())<=best+slack) candidates.push_back(v);
        uniform_int_distribution<size_t> dist(0,candidates.size()-1);
        int v=candidates[dist(rng)];
        order.push_back(v);
        vector<int> nbrs(adj[v].begin(),adj[v].end());
        for (size_t a=0;a<nbrs.size();++a) {
            int x=nbrs[a];
            for (size_t b=a+1;b<nbrs.size();++b) {
                int y=nbrs[b];
                if (adj[x].insert(y).second) adj[y].insert(x);
            }
            adj[x].erase(v);
        }
        adj[v].clear();
        active[v]=0;
    }
    return order;
}

struct OrderResult { string name; vector<int> permutation; vector<int> widths; double seconds=0; };
struct Point { size_t ordering; int t; int width; };

bool dominates(const Point& a,const Point& b) {
    return a.t<=b.t && a.width<=b.width && (a.t<b.t || a.width<b.width);
}

vector<Point> paretoFront(const vector<OrderResult>& orders, size_t first, size_t last) {
    vector<Point> front;
    const int n=static_cast<int>(orders.at(0).permutation.size());
    // At each threshold, only the lowest width across all orderings can be Pareto optimal.
    for (int t=0;t<n;++t) {
        int w=numeric_limits<int>::max();
        size_t best=first;
        for (size_t k=first;k<last;++k)
            if (orders[k].widths[t]<w) {w=orders[k].widths[t];best=k;}
        Point cand{best,t,w};
        bool rejected=false;
        for (auto &old:front) if (old.width<=cand.width) {rejected=true;break;}
        if (!rejected) front.push_back(cand);
    }
    return front;
}

vector<Point> evenlySample(const vector<Point>& front,size_t limit) {
    if (front.size()<=limit) return front;
    vector<Point> output;
    for (size_t i=0;i<limit;++i) output.push_back(front[i*(front.size()-1)/(limit-1)]);
    return output;
}

void writeJSON(const string& path,const string& problem,const vector<OrderResult>& orders,const vector<Point>& chosen) {
    fs::path parent=fs::path(path).parent_path();
    if (!parent.empty()) fs::create_directories(parent);
    ofstream out(path);
    if (!out) throw runtime_error("Cannot write " + path);
    out << "[\n  {\n    \"decisionVector\": [\n";
    for (size_t i=0;i<chosen.size();++i) {
        const auto& p=chosen[i];
        const auto& perm=orders[p.ordering].permutation;
        out << "      [";
        for (int v:perm) out << v << ", ";
        out << p.t << "]" << (i+1<chosen.size()?",":"") << "\n";
    }
    out << "    ],\n    \"problem\": \""<<problem<<"\",\n"
           "    \"challenge\": \"spoc-3-torso-decompositions\"\n  }\n]\n";
}

void writeReport(const string& path,const vector<OrderResult>& orders,const vector<Point>& baseline,const vector<Point>& enhanced) {
    fs::path parent=fs::path(path).parent_path();
    if (!parent.empty()) fs::create_directories(parent);
    ofstream out(path);
    if (!out) throw runtime_error("Cannot write report " + path);
    out << "group,ordering,threshold,torso_size,torso_width\n";
    const int n=static_cast<int>(orders[0].permutation.size());
    for (const auto& p:baseline)
        out << "baseline," << orders[p.ordering].name << ','<<p.t<<','<<n-p.t<<','<<p.width<<'\n';
    for (const auto& p:enhanced)
        out << "improved," << orders[p.ordering].name << ','<<p.t<<','<<n-p.t<<','<<p.width<<'\n';
}

int main(int argc,char** argv) {
    try {
        if (argc<4) {
            cerr << "Usage: ESA-SpOC3-CPP <graph.gr> <small-graph|medium-graph|large-graph> <output.json> [seed=42] [greedy_runs=3]\n";
            return 1;
        }
        string graphPath=argv[1],problem=argv[2],output=argv[3];
        if (problem!="small-graph" && problem!="medium-graph" && problem!="large-graph")
            throw runtime_error("Invalid ESA problem name");
        unsigned seed=argc>4?static_cast<unsigned>(stoul(argv[4])):42;
        int runs=argc>5?stoi(argv[5]):3;
        if (runs<1 || runs>20) throw runtime_error("greedy_runs must be between 1 and 20");
        mt19937 rng(seed);
        Graph g=readGraph(graphPath);
        int n=static_cast<int>(g.adj.size());
        cout<<"Graph vertices: "<<n<<", edges: "<<g.edges<<"\n";
        vector<OrderResult> orders;
        vector<int> identity(n);iota(identity.begin(),identity.end(),0);
        orders.push_back({"original",identity,{}});
        auto staticDegree=identity;
        stable_sort(staticDegree.begin(),staticDegree.end(),[&](int a,int b) {
            return g.adj[a].size()<g.adj[b].size();
        });
        orders.push_back({"static-degree",move(staticDegree),{}});
        const size_t baselineCount=orders.size();
        for (int i=0;i<runs;++i) {
            cout<<"Generating minimum-degree ordering "<<i+1<<"/"<<runs<<"..."<<flush;
            auto start=chrono::steady_clock::now();
            auto p=minimumDegreeOrder(g,rng,i==0?0:1);
            auto elapsed=chrono::duration<double>(chrono::steady_clock::now()-start).count();
            cout<<" done ("<<fixed<<setprecision(2)<<elapsed<<"s)\n";
            orders.push_back({"dynamic-min-degree-"+to_string(i+1),move(p),{}});
        }
        for (auto& item:orders) {
            cout<<"Evaluating "<<item.name<<"..."<<flush;
            auto start=chrono::steady_clock::now();
            item.widths=suffixWidths(g,item.permutation);
            item.seconds=chrono::duration<double>(chrono::steady_clock::now()-start).count();
            cout<<" done ("<<fixed<<setprecision(2)<<item.seconds<<"s)\n";
        }
        auto baseline=paretoFront(orders,0,baselineCount);
        auto improved=paretoFront(orders,0,orders.size());
        auto chosen=evenlySample(improved,20);
        writeJSON(output,problem,orders,chosen);
        auto reportPath=fs::path(output).parent_path() / "comparison.csv";
        writeReport(reportPath.string(),orders,baseline,improved);
        cout<<"Baseline Pareto points: "<<baseline.size()<<"\n";
        cout<<"Improved Pareto points: "<<improved.size()<<"\n";
        cout<<"Saved "<<chosen.size()<<" submission candidates: "<<output<<"\n";
        cout<<"Saved comparison data: "<<reportPath.string()<<"\n";
        cout<<"Sampled candidate solutions:\n";
        for (const auto& p:chosen)
            cout<<"  size="<<n-p.t<<" width="<<p.width<<" from "<<orders[p.ordering].name<<"\n";
        cout<<"Note: objective calculations are based on the published description; official ESA scoring not independently checked.\n";
        return 0;
    } catch(const exception& e) {cerr<<"ERROR: "<<e.what()<<'\n';return 1;}
}
