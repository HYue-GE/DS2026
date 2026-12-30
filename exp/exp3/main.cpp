// exp3 中国计量大学校园导航 —— 自编邻接矩阵 MatrixGraph + 自编队列 Queue 的 BFS
//      + 邻接矩阵 O(V^2) 的 Dijkstra；选做：邻接表 ListGraph + 完全二叉堆的 Dijkstra
// 用法：
//   exp3                                  内置演示（同一进程内完成全部演示与封路/恢复/不可达）
//   exp3 <campus_map.txt>                 从标准输入逐行读命令（bfs/distance/close/open/quit）
//   exp3 <campus_map.txt> <queries.txt>   批处理命令文件
//   exp3 --list <campus_map.txt> [queries.txt]   距离查询改用邻接表 + 自编二叉堆（选做）
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "mystl/my_graph.h"
#include "mystl/my_vector.h"

using mystl::MatrixGraph;
using mystl::ListGraph;
using mystl::vector;

namespace {

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
}

struct Place {
    int id;
    std::string name;
    Place() : id(0), name() {}
};

struct Answer {
    bool ok;
    std::string error;
    vector<int> path;
    int segments;
    long long distance;
    Answer() : ok(false), error(), path(), segments(0), distance(0) {}
};

class Navigator {
public:
    Navigator() : places_(), mat_(), list_(), n_(0), edgeCount_(0) {}

    int n() const { return n_; }
    int edgeCount() const { return edgeCount_; }
    const MatrixGraph& matrix() const { return mat_; }
    const ListGraph& list() const { return list_; }

    std::string idOf(int idx) const {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%02d", idx + 1);
        return std::string(buf);
    }
    const std::string& nameOf(int idx) const { return places_[idx].name; }

    // 读取地图文件：首行 n m，随后 n 行 "编号 名称"，随后 m 行 "端点 端点 距离"
    bool load(const std::string& path, std::string& err) {
        std::ifstream in(path.c_str());
        if (!in) { err = "无法打开地图文件: " + path; return false; }
        int n = 0, m = 0;
        if (!(in >> n >> m)) { err = "地图格式错误：首行应为 地点数 道路数"; return false; }
        if (n <= 0 || n > 100000) { err = "地图格式错误：地点数非法"; return false; }
        if (m < 0) { err = "地图格式错误：道路数非法"; return false; }
        n_ = n;
        places_ = vector<Place>(n);
        vector<char> seen(n, 0);
        for (int i = 0; i < n; ++i) {
            int id = 0;
            std::string nm;
            if (!(in >> id >> nm)) { err = "地图格式错误：地点记录不足 " + std::to_string(n) + " 行"; return false; }
            if (id < 1 || id > n) { err = "地图格式错误：地点编号越界 " + std::to_string(id); return false; }
            if (seen[id - 1]) { err = "地图格式错误：地点编号重复 " + std::to_string(id); return false; }
            seen[id - 1] = 1;
            places_[id - 1].id = id;
            places_[id - 1].name = nm;
        }
        for (int i = 0; i < n; ++i) {
            if (!seen[i]) { err = "地图格式错误：缺少地点编号 " + std::to_string(i + 1); return false; }
        }
        mat_.init(n);
        list_.init(n);
        edgeCount_ = 0;
        for (int i = 0; i < m; ++i) {
            int u = 0, v = 0, w = 0;
            if (!(in >> u >> v >> w)) { err = "地图格式错误：道路记录不足 " + std::to_string(m) + " 行"; return false; }
            if (u < 1 || u > n || v < 1 || v > n) { err = "地图格式错误：道路端点编号越界"; return false; }
            if (u == v) { err = "地图格式错误：道路两端点相同"; return false; }
            if (w <= 0) { err = "地图格式错误：道路距离必须为正整数"; return false; }
            if (mat_.hasOrigEdge(u - 1, v - 1)) { err = "地图格式错误：重复录入同一对端点"; return false; }
            mat_.addEdge(u - 1, v - 1, w);
            list_.addEdge(u - 1, v - 1, w);
            ++edgeCount_;
        }
        return true;
    }

    Answer query(int mode, int s, int t, int via, bool useHeap) const {
        Answer ans;
        if (via == -1) {
            if (!leg(mode, s, t, useHeap, ans.path, ans.distance)) {
                ans.error = "地点 " + idOf(s) + " 无法到达 " + idOf(t) + "（不可达）";
                return ans;
            }
            ans.segments = static_cast<int>(ans.path.size()) - 1;
            ans.ok = true;
            return ans;
        }
        vector<int> p1, p2;
        long long d1 = 0, d2 = 0;
        if (!leg(mode, s, via, useHeap, p1, d1)) {
            ans.error = "地点 " + idOf(s) + " 无法到达经停点 " + idOf(via) + "（不可达）";
            return ans;
        }
        if (!leg(mode, via, t, useHeap, p2, d2)) {
            ans.error = "经停点 " + idOf(via) + " 无法到达 " + idOf(t) + "（不可达）";
            return ans;
        }
        ans.path = p1;
        for (std::size_t i = 1; i < p2.size(); ++i) ans.path.push_back(p2[i]); // 经停点只保留一次
        ans.segments = static_cast<int>(ans.path.size()) - 1;
        ans.distance = d1 + d2;
        ans.ok = true;
        return ans;
    }

    std::string formatPath(const vector<int>& path) const {
        std::string s;
        for (std::size_t i = 0; i < path.size(); ++i) {
            if (i) s += " → ";
            s += idOf(path[i]);
            s += " ";
            s += nameOf(path[i]);
        }
        return s;
    }

    // 执行一条命令；返回 false 表示 quit
    bool exec(const std::string& line, std::ostream& out, bool useHeap) {
        std::istringstream iss(line);
        std::string cmd;
        if (!(iss >> cmd)) return true;
        vector<std::string> args;
        std::string a;
        while (iss >> a) args.push_back(a);
        if (cmd == "quit" || cmd == "exit") return false;
        if (cmd == "help") {
            out << "命令：bfs <起点> <终点> [经停点] | distance <起点> <终点> [经停点] | close <端点1> <端点2> | open <端点1> <端点2> | quit\n";
            return true;
        }
        if (cmd == "bfs" || cmd == "distance") {
            if (args.size() != 2 && args.size() != 3) {
                out << "错误：命令格式应为 " << cmd << " <起点> <终点> [经停点]\n";
                return true;
            }
            int s = -1, t = -1, via = -1;
            std::string e;
            s = parseId(args[0], e);
            if (s < 0) { out << "错误：" << e << "\n"; return true; }
            t = parseId(args[1], e);
            if (t < 0) { out << "错误：" << e << "\n"; return true; }
            if (args.size() == 3) {
                via = parseId(args[2], e);
                if (via < 0) { out << "错误：" << e << "\n"; return true; }
            }
            Answer ans = query(cmd == "bfs" ? 0 : 1, s, t, via, useHeap);
            if (!ans.ok) { out << "错误：" << ans.error << "\n"; return true; }
            out << formatPath(ans.path) << "\n";
            out << ans.segments << " 段、" << ans.distance << " 米\n";
            return true;
        }
        if (cmd == "close" || cmd == "open") {
            if (args.size() != 2) {
                out << "错误：命令格式应为 " << cmd << " <端点1> <端点2>\n";
                return true;
            }
            std::string e;
            int u = parseId(args[0], e);
            if (u < 0) { out << "错误：" << e << "\n"; return true; }
            int v = parseId(args[1], e);
            if (v < 0) { out << "错误：" << e << "\n"; return true; }
            if (u == v) { out << "错误：道路两端点不能相同\n"; return true; }
            if (cmd == "close") {
                if (!mat_.hasOrigEdge(u, v)) {
                    out << "错误：" << idOf(u) << " 与 " << idOf(v) << " 之间没有道路，无法封闭\n";
                    return true;
                }
                if (!mat_.hasEdge(u, v)) {
                    out << "提示：道路 " << idOf(u) << "—" << idOf(v) << " 已经处于封闭状态\n";
                    return true;
                }
                mat_.removeEdge(u, v);
                list_.removeEdge(u, v);
                out << "已封闭道路 " << idOf(u) << "—" << idOf(v) << "（双向同时失效）\n";
            } else {
                if (!mat_.hasOrigEdge(u, v)) {
                    out << "错误：" << idOf(u) << " 与 " << idOf(v) << " 之间本来没有道路，无法恢复\n";
                    return true;
                }
                if (mat_.hasEdge(u, v)) {
                    out << "提示：道路 " << idOf(u) << "—" << idOf(v) << " 本来就通行\n";
                    return true;
                }
                mat_.restoreEdge(u, v);
                list_.addEdge(u, v, mat_.weight(u, v));
                out << "已恢复道路 " << idOf(u) << "—" << idOf(v) << "（双向，原距离 " << mat_.weight(u, v) << " 米）\n";
            }
            return true;
        }
        out << "错误：未知命令 '" << cmd << "'（可用 bfs / distance / close / open / quit，help 查看帮助）\n";
        return true;
    }

private:
    int parseId(const std::string& tok, std::string& err) const {
        if (tok.empty()) { err = "缺少地点编号"; return -1; }
        long long v = 0;
        for (std::size_t i = 0; i < tok.size(); ++i) {
            char c = tok[i];
            if (c < '0' || c > '9') { err = "无效地点编号 " + tok; return -1; }
            v = v * 10 + (c - '0');
            if (v > 100000000LL) { err = "无效地点编号 " + tok; return -1; }
        }
        if (v < 1 || v > n_) { err = "无效地点编号 " + tok; return -1; }
        return static_cast<int>(v) - 1;
    }

    // 求一段最短路/最少段路径；成功时 path 为完整结点序列（s..t），distance 为该路径的边权和
    bool leg(int mode, int s, int t, bool useHeap, vector<int>& path, long long& distance) const {
        path.clear();
        if (s == t) {
            path.push_back(s);
            distance = 0;
            return true;
        }
        if (mode == 0) {
            vector<int> prev;
            int segs = 0;
            if (!mystl::bfs_path(mat_, s, t, prev, segs)) return false;
            mystl::build_path(prev, s, t, path);
            long long d = 0;
            for (std::size_t i = 1; i < path.size(); ++i) d += mat_.weight(path[i - 1], path[i]);
            distance = d;
            return true;
        }
        vector<long long> dist;
        vector<int> prev;
        long long best = 0;
        bool ok = useHeap ? mystl::dijkstra_heap(list_, s, t, dist, prev, best)
                          : mystl::dijkstra(mat_, s, t, dist, prev, best);
        if (!ok) return false;
        mystl::build_path(prev, s, t, path);
        distance = best;
        return true;
    }

    vector<Place> places_;
    MatrixGraph mat_;
    ListGraph list_;
    int n_;
    int edgeCount_;
};

void runCmd(Navigator& nav, const std::string& cmd, bool useHeap, std::ostream& out) {
    out << "> " << cmd << "\n";
    nav.exec(cmd, out, useHeap);
}

void printUsage() {
    std::cerr << "用法:\n"
              << "  exp3                                    内置演示\n"
              << "  exp3 <campus_map.txt>                   从标准输入读命令\n"
              << "  exp3 <campus_map.txt> <queries.txt>     批处理命令文件\n"
              << "  exp3 --list <campus_map.txt> [q.txt]    距离查询用邻接表+二叉堆（选做）\n";
}

void runDemo() {
    std::cout << "========== 实验三 中国计量大学校园导航：内置演示 ==========\n";
    Navigator nav;
    std::string err;
    if (!nav.load("exp/exp3/data/campus_map.txt", err)) {
        std::cout << "错误：" << err << "（请在仓库根目录运行）\n";
        return;
    }
    std::cout << "地图：exp/exp3/data/campus_map.txt —— " << nav.n() << " 个地点、" << nav.edgeCount()
              << " 条双向道路（邻接矩阵 " << nav.n() << "×" << nav.n() << "，每对端点占 2 个方向）\n\n";
    std::cout << "---- 同一进程内顺序执行：BFS / Dijkstra / 经停 / 封路 / 恢复 / 反向 / 边界 ----\n";
    const char* cmds[] = {
        "bfs 01 08",
        "distance 01 08",
        "distance 01 08 02",
        "close 09 30",
        "bfs 01 08",
        "distance 01 08",
        "bfs 08 01",
        "distance 08 01",
        "close 09 30",
        "open 09 30",
        "distance 01 08",
        "bfs 01 08",
        "bfs 02 02",
        "distance 02 02",
        "bfs 99 01",
        "distance 01 08 99",
        "distance 01 08 01",
        "close 01 03",
        "open 01 03",
        "fly 01 08",
    };
    for (std::size_t i = 0; i < sizeof(cmds) / sizeof(cmds[0]); ++i) runCmd(nav, cmds[i], false, std::cout);

    std::cout << "\n---- 验收要点逐项核对 ----\n";
    struct Expect {
        const char* what;
        const char* detail;
    };
    Expect expects[] = {
        {"BFS 01→08：最少路段", "01→06→08，2 段、440 米（段数最少优先于距离）"},
        {"Dijkstra 01→08：最短距离", "01→09→30→08，3 段、310 米"},
        {"经停 02 明德南楼", "01→02→04→09→30→08，5 段、385 米，经停点只出现一次"},
        {"封 09—30 后 01→08", "改走 01→06→08，440 米；反向 08→01 同样 440 米"},
        {"恢复 09—30 后", "回到 01→09→30→08，310 米"},
        {"同点 02→02", "0 段、0 米"},
        {"无效编号 99", "报“无效地点编号 99”，不崩溃"},
    };
    for (std::size_t i = 0; i < sizeof(expects) / sizeof(expects[0]); ++i) {
        std::cout << "  [" << expects[i].what << "] 期望：" << expects[i].detail << "\n";
    }

    // 选做：邻接表 + 自编完全二叉堆的 Dijkstra，与矩阵版对照
    std::cout << "\n---- 选做：邻接表 ListGraph + 完全二叉堆 CompleteHeap 的 Dijkstra ----\n";
    bool same = true;
    const char* probe[] = {"01 08", "01 08 02", "08 01", "01 15"};
    std::ostringstream a1, a2;
    for (std::size_t i = 0; i < 4; ++i) {
        std::string q = std::string("distance ") + probe[i];
        std::ostringstream m1, m2;
        nav.exec(q, m1, false);
        nav.exec(q, m2, true);
        if (m1.str() != m2.str()) same = false;
    }
    runCmd(nav, "distance 01 08", true, std::cout);
    runCmd(nav, "distance 01 08 02", true, std::cout);
    runCmd(nav, "close 09 30", true, std::cout);
    runCmd(nav, "distance 01 08", true, std::cout);
    runCmd(nav, "open 09 30", true, std::cout);
    runCmd(nav, "distance 01 08", true, std::cout);
    std::cout << "  矩阵版与邻接表+堆版结果对照：" << (same ? "一致" : "不一致") << "\n";
    std::cout << "  空间对照：邻接矩阵 " << nav.n() * nav.n() * static_cast<int>(sizeof(int)) << " 字节（" << nav.n() << "² int，含备份共 "
              << 2 * nav.n() * nav.n() * static_cast<int>(sizeof(int)) << " 字节）；邻接表 2×" << nav.edgeCount() << " 条有向边 × 8 字节 = "
              << 2 * nav.edgeCount() * 8 << " 字节 + 表头 " << nav.n() * static_cast<int>(sizeof(void*)) << " 字节\n";

    // 测试地图：01 → 15 不可达
    std::cout << "\n---- 测试地图 exp/exp3/data/campus_map_unreachable.txt（验收不可达）----\n";
    Navigator nav2;
    if (!nav2.load("exp/exp3/data/campus_map_unreachable.txt", err)) {
        std::cout << "错误：" << err << "\n";
    } else {
        std::cout << "地图：" << nav2.n() << " 个地点、" << nav2.edgeCount() << " 条双向道路\n";
        runCmd(nav2, "bfs 01 15", false, std::cout);
        runCmd(nav2, "distance 01 15", false, std::cout);
        runCmd(nav2, "distance 01 15 02", false, std::cout);
        runCmd(nav2, "bfs 01 08", false, std::cout);
        runCmd(nav2, "distance 01 08", false, std::cout);
    }
    std::cout << "\n复杂度：邻接矩阵 BFS O(V^2)、Dijkstra O(V^2)、空间 O(V^2)（V=32 时 1024 个矩阵单元）；路径还原 O(V)。\n";
}

int runBatch(Navigator& nav, std::istream& in, std::ostream& out, bool useHeap) {
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        bool blank = true;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (!std::isspace(static_cast<unsigned char>(line[i]))) { blank = false; break; }
        }
        if (blank) continue;
        if (!nav.exec(line, out, useHeap)) break;
    }
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    initConsole();
    if (argc == 1 || std::string(argv[1]) == "--demo") {
        runDemo();
        return 0;
    }
    if (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help") {
        printUsage();
        return 0;
    }
    bool useHeap = false;
    int argi = 1;
    if (std::string(argv[argi]) == "--list") {
        useHeap = true;
        ++argi;
    }
    if (argi >= argc) {
        printUsage();
        return 1;
    }
    Navigator nav;
    std::string err;
    if (!nav.load(argv[argi], err)) {
        std::cout << "错误：" << err << "\n";
        return 1;
    }
    std::cout << "地图：" << argv[argi] << " —— " << nav.n() << " 个地点、" << nav.edgeCount() << " 条双向道路"
              << (useHeap ? "（distance 使用邻接表+自编二叉堆）" : "（distance 使用邻接矩阵 O(V^2)）") << "\n";
    std::cout << "输入命令：bfs <起点> <终点> [经停点] / distance <起点> <终点> [经停点] / close <u> <v> / open <u> <v> / quit\n";
    if (argi + 1 < argc) {
        std::ifstream qf(argv[argi + 1]);
        if (!qf) {
            std::cerr << "无法打开查询文件: " << argv[argi + 1] << "\n";
            return 1;
        }
        return runBatch(nav, qf, std::cout, useHeap);
    }
    return runBatch(nav, std::cin, std::cout, useHeap);
}
