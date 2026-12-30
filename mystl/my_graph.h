#pragma once
// mystl::MatrixGraph / ListGraph —— 邻接矩阵图、邻接表图
// mystl::bfs_path —— 自编队列实现的广度优先（最少路段）
// mystl::dijkstra / dijkstra_heap —— 邻接矩阵 O(V^2) 与 优先队列 O((V+E)logV) 的最短距离
#include <cstddef>
#include "my_vector.h"
#include "my_stack.h"
#include "my_queue.h"
#include "my_heap.h"

namespace mystl {

class MatrixGraph {
public:
    static const int INF = 0x3f3f3f3f;

    MatrixGraph() : n_(0), mat_(), orig_() {}
    explicit MatrixGraph(int n) : n_(0), mat_(), orig_() { init(n); }

    void init(int n) {
        n_ = n;
        mat_ = vector<int>(static_cast<std::size_t>(n) * n, INF);
        orig_ = mat_;
    }
    int n() const { return n_; }

    // 首次录入：同时写入当前矩阵与原始矩阵（无向边写两个方向）
    void addEdge(int u, int v, int w) {
        mat_[static_cast<std::size_t>(u) * n_ + v] = w;
        mat_[static_cast<std::size_t>(v) * n_ + u] = w;
        orig_[static_cast<std::size_t>(u) * n_ + v] = w;
        orig_[static_cast<std::size_t>(v) * n_ + u] = w;
    }
    bool hasEdge(int u, int v) const { return mat_[static_cast<std::size_t>(u) * n_ + v] != INF; }
    bool hasOrigEdge(int u, int v) const { return orig_[static_cast<std::size_t>(u) * n_ + v] != INF; }
    int weight(int u, int v) const { return mat_[static_cast<std::size_t>(u) * n_ + v]; }
    int origWeight(int u, int v) const { return orig_[static_cast<std::size_t>(u) * n_ + v]; }

    // 封路：当前有边则两端置 INF
    bool removeEdge(int u, int v) {
        if (!hasEdge(u, v)) return false;
        mat_[static_cast<std::size_t>(u) * n_ + v] = INF;
        mat_[static_cast<std::size_t>(v) * n_ + u] = INF;
        return true;
    }
    // 恢复：原本有边且当前已封，则按原始权值恢复两端
    bool restoreEdge(int u, int v) {
        if (!hasOrigEdge(u, v) || hasEdge(u, v)) return false;
        int w = origWeight(u, v);
        mat_[static_cast<std::size_t>(u) * n_ + v] = w;
        mat_[static_cast<std::size_t>(v) * n_ + u] = w;
        return true;
    }
    int degree(int u) const {
        int d = 0;
        for (int v = 0; v < n_; ++v) if (hasEdge(u, v)) ++d;
        return d;
    }
    template <class Fn>
    void forEachNeighbor(int u, Fn fn) const {
        for (int v = 0; v < n_; ++v) {
            int w = mat_[static_cast<std::size_t>(u) * n_ + v];
            if (w != INF) fn(v, w);
        }
    }

private:
    int n_;
    vector<int> mat_;
    vector<int> orig_;
};

class ListGraph {
public:
    struct Edge {
        int to;
        int w;
    };

    ListGraph() : n_(0), adj_() {}
    explicit ListGraph(int n) : n_(0), adj_() { init(n); }

    void init(int n) {
        n_ = n;
        adj_ = vector<vector<Edge> >(n);
    }
    int n() const { return n_; }
    void addEdge(int u, int v, int w) {
        Edge a; a.to = v; a.w = w; adj_[u].push_back(a);
        Edge b; b.to = u; b.w = w; adj_[v].push_back(b);
    }
    bool removeEdge(int u, int v) { return removeOne(u, v) && removeOne(v, u); }
    bool hasEdge(int u, int v) const { return weight(u, v) != -1; }
    int weight(int u, int v) const {
        for (std::size_t i = 0; i < adj_[u].size(); ++i) if (adj_[u][i].to == v) return adj_[u][i].w;
        return -1;
    }
    template <class Fn>
    void forEachNeighbor(int u, Fn fn) const {
        for (std::size_t i = 0; i < adj_[u].size(); ++i) fn(adj_[u][i].to, adj_[u][i].w);
    }
    std::size_t arcCount() const {
        std::size_t c = 0;
        for (int i = 0; i < n_; ++i) c += adj_[i].size();
        return c;
    }

private:
    bool removeOne(int u, int v) {
        for (std::size_t i = 0; i < adj_[u].size(); ++i) {
            if (adj_[u][i].to == v) {
                adj_[u][i] = adj_[u].back();
                adj_[u].pop_back();
                return true;
            }
        }
        return false;
    }

    int n_;
    vector<vector<Edge> > adj_;
};

// 由 prev 还原 s -> t 的正序路径（使用自编栈逆序）；prev[s] 必须指向自身
inline void build_path(const vector<int>& prev, int s, int t, vector<int>& out) {
    out.clear();
    Stack<int> st;
    int cur = t;
    st.push(cur);
    while (cur != s) {
        cur = prev[cur];
        st.push(cur);
    }
    while (!st.empty()) {
        out.push_back(st.top());
        st.pop();
    }
}

// BFS：最少路段数；返回是否可达；prev 中 prev[s]=s
inline bool bfs_path(const MatrixGraph& g, int s, int t, vector<int>& prev, int& segments) {
    int n = g.n();
    prev = vector<int>(n, -1);
    if (s < 0 || s >= n || t < 0 || t >= n) return false;
    prev[s] = s;
    Queue<int> q;
    q.push(s);
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        if (u == t) break;
        for (int v = 0; v < n; ++v) { // 邻居按编号升序扫描，结果确定
            if (prev[v] == -1 && g.hasEdge(u, v)) {
                prev[v] = u;
                q.push(v);
            }
        }
    }
    if (prev[t] == -1) return false;
    int segs = 0;
    for (int cur = t; cur != s; cur = prev[cur]) ++segs;
    segments = segs;
    return true;
}

// Dijkstra（邻接矩阵，O(V^2)，线性选最小未访问顶点；并列取小编号）
inline bool dijkstra(const MatrixGraph& g, int s, int t, vector<long long>& dist, vector<int>& prev, long long& best) {
    const long long BIG = (1LL << 60);
    int n = g.n();
    dist = vector<long long>(n, BIG);
    prev = vector<int>(n, -1);
    vector<char> vis(n, 0);
    if (s < 0 || s >= n || t < 0 || t >= n) return false;
    dist[s] = 0;
    for (int iter = 0; iter < n; ++iter) {
        int u = -1;
        for (int i = 0; i < n; ++i) {
            if (!vis[i] && dist[i] < BIG && (u == -1 || dist[i] < dist[u])) u = i;
        }
        if (u == -1) break;
        vis[u] = 1;
        if (u == t) break;
        for (int v = 0; v < n; ++v) {
            int w = g.weight(u, v);
            if (w != MatrixGraph::INF && !vis[v] && dist[u] + w < dist[v]) {
                dist[v] = dist[u] + w;
                prev[v] = u;
            }
        }
    }
    if (dist[t] >= BIG) return false;
    best = dist[t];
    return true;
}

// Dijkstra（自编完全二叉堆 + 邻接表，O((V+E)logV)）
template <class G>
inline bool dijkstra_heap(const G& g, int s, int t, vector<long long>& dist, vector<int>& prev, long long& best) {
    const long long BIG = (1LL << 60);
    struct Item { long long d; int v; };
    struct Cmp {
        bool operator()(const Item& a, const Item& b) const {
            if (a.d != b.d) return a.d < b.d;
            return a.v < b.v;
        }
    };
    int n = g.n();
    dist = vector<long long>(n, BIG);
    prev = vector<int>(n, -1);
    if (s < 0 || s >= n || t < 0 || t >= n) return false;
    CompleteHeap<Item, Cmp> pq;
    dist[s] = 0;
    Item first; first.d = 0; first.v = s;
    pq.push(first);
    while (!pq.empty()) {
        Item it = pq.top();
        pq.pop();
        if (it.d != dist[it.v]) continue;
        if (it.v == t) break;
        int u = it.v;
        g.forEachNeighbor(u, [&](int to, int w) {
            if (dist[u] + w < dist[to]) {
                dist[to] = dist[u] + w;
                prev[to] = u;
                Item nx; nx.d = dist[to]; nx.v = to;
                pq.push(nx);
            }
        });
    }
    if (dist[t] >= BIG) return false;
    best = dist[t];
    return true;
}

} // namespace mystl
