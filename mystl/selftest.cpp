// mystl/selftest.cpp —— 自编库验证入口：逐结构跑断言，打印 [PASS]/[FAIL]，全部通过返回 0
// 编译（仓库根目录）：g++ -std=c++17 -O2 -I. mystl/selftest.cpp -o selftest
#include <cstdio>
#include <cstdlib>
#include <string>
#include <sstream>
#include <vector>
#include <set>
#include <algorithm>
#include <random>

#include "my_vector.h"
#include "my_list.h"
#include "my_stack.h"
#include "my_queue.h"
#include "my_bitmap.h"
#include "my_bintree.h"
#include "my_heap.h"
#include "my_leftist_heap.h"
#include "my_bst.h"
#include "my_avl.h"
#include "my_splay.h"
#include "my_rbtree.h"
#include "my_btree.h"
#include "my_hashtable.h"
#include "my_skiplist.h"
#include "my_graph.h"
#include "my_sort.h"

static int g_pass = 0, g_fail = 0;

static void check(bool cond, const char* what) {
    if (cond) { ++g_pass; }
    else { ++g_fail; std::printf("  [FAIL] %s\n", what); }
}

// 通用比较器（升序），按 int 键
struct IntLess {
    bool operator()(int a, int b) const { return a < b; }
};

static void test_vector() {
    std::printf("[test] vector\n");
    mystl::vector<int> v;
    for (int i = 0; i < 1000; ++i) v.push_back(i);
    check(v.size() == 1000 && v.capacity() >= 1000, "push_back/size/capacity");
    check(v.front() == 0 && v.back() == 999 && v[500] == 500, "front/back/[]");
    mystl::vector<int> c(v);
    check(c.size() == 1000 && c[999] == 999, "copy ctor");
    mystl::vector<int> d;
    d = c;
    check(d.size() == 1000 && d[123] == 123, "copy assign");
    d.pop_back();
    check(d.size() == 999 && d.back() == 998, "pop_back");
    bool threw = false;
    try { (void)v.at(1000); } catch (const std::out_of_range&) { threw = true; }
    check(threw, "at() throws");
    v.resize(10);
    check(v.size() == 10, "resize shrink");
    v.resize(20);
    check(v.size() == 20 && v[15] == 0, "resize grow zero-fill");
    v.clear();
    check(v.empty(), "clear");
}

static void test_list() {
    std::printf("[test] list\n");
    mystl::list<int> l;
    for (int i = 0; i < 10; ++i) l.push_back(i);
    l.push_front(-1);
    check(l.size() == 11 && l.front() == -1 && l.back() == 9, "push_back/push_front");
    int sum = 0;
    for (mystl::list<int>::iterator it = l.begin(); it != l.end(); ++it) sum += *it;
    check(sum == 44, "iterate sum");
    mystl::list<int>::iterator it = l.begin();
    ++it; ++it; // 指向 1
    it = l.insert(it, 99);
    check(*it == 99 && l.size() == 12, "insert");
    it = l.erase(it);
    check(*it == 1 && l.size() == 11, "erase returns next");
    mystl::list<int> c(l);
    check(c.size() == 11 && c.back() == 9, "copy ctor");
    l.pop_front();
    l.pop_back();
    check(l.front() == 0 && l.back() == 8 && l.size() == 9, "pop_front/pop_back");
}

static void test_stack_queue() {
    std::printf("[test] stack / queue\n");
    mystl::Stack<int> s;
    for (int i = 0; i < 5; ++i) s.push(i);
    check(s.top() == 4 && s.size() == 5, "stack push/top");
    s.pop(); s.pop();
    check(s.top() == 2 && s.size() == 3, "stack pop");
    mystl::LinkedStack<int> ls;
    ls.push(1); ls.push(2);
    check(ls.top() == 2 && ls.size() == 2, "LinkedStack");

    mystl::Queue<int> q;
    for (int i = 0; i < 100; ++i) q.push(i);
    check(q.size() == 100 && q.front() == 0 && q.back() == 99, "queue push");
    int x = -1;
    for (int i = 0; i < 50; ++i) { x = q.front(); q.pop(); }
    check(x == 49 && q.front() == 50 && q.size() == 50, "queue pop/front");
    for (int i = 100; i < 200; ++i) q.push(i); // 触发回绕与扩容
    check(q.size() == 150 && q.front() == 50 && q.back() == 199, "queue grow/wrap");
    int sum = 0;
    while (!q.empty()) { sum += q.front(); q.pop(); }
    check(sum == (50 + 99) * 50 / 2 + (100 + 199) * 100 / 2, "queue drain order");
}

static void test_bitmap() {
    std::printf("[test] bitmap\n");
    mystl::Bitmap b;
    const char* bits = "000101011";
    for (int i = 0; i < 9; ++i) b.pushBit(bits[i] == '1');
    check(b.size() == 9, "pushBit size");
    check(b.toString() == "000101011", "pushBit toString");
    check(b.count() == 4, "count");
    mystl::Bitmap c(130);
    c.set(0); c.set(63); c.set(64); c.set(129);
    check(c.test(0) && c.test(63) && c.test(64) && c.test(129), "set/test cross word");
    check(!c.test(1) && c.count() == 4 && c.size() == 130, "reset/clear bits");
    c.reset(64);
    check(!c.test(64) && c.count() == 3, "reset");
    bool threw = false;
    try { c.test(130); } catch (const std::out_of_range&) { threw = true; }
    check(threw, "range check");
}

static void test_bintree() {
    std::printf("[test] bintree\n");
    // 树形（层序）：A(B(D,E), C(F))  即 A 左 B 右 C，B 左 D 右 E，C 左 F
    //        A
    //      /   \ (B 为左孩子, C 为右孩子)
    //     B     C
    //    / \   /
    //   D   E F
    mystl::BinTree<char> t;
    int a = t.addNode('A'), b = t.addNode('B'), c = t.addNode('C');
    int d = t.addNode('D'), e = t.addNode('E'), f = t.addNode('F');
    t.attach(a, b, c);
    t.attach(b, d, e);
    t.attach(c, f, -1);
    t.setRoot(a);
    std::string pre, in, post;
    t.preorder(a, [&](int, char ch) { pre.push_back(ch); });
    t.inorder(a, [&](int, char ch) { in.push_back(ch); });
    t.postorder(a, [&](int, char ch) { post.push_back(ch); });
    check(pre == "ABDECF", "preorder");
    check(in == "DBEAFC", "inorder");
    check(post == "DEBFCA", "postorder");
    check(t.height() == 3 && t.nodeCount() == 6, "height/nodeCount");
    check(t.isLeaf(d) && !t.isLeaf(b) && t.parent(e) == b, "isLeaf/parent");
}

static void test_heap() {
    std::printf("[test] CompleteHeap\n");
    mystl::CompleteHeap<int> h;
    std::mt19937 rng(7);
    std::vector<int> ref;
    for (int i = 0; i < 500; ++i) { int x = static_cast<int>(rng() % 10000); h.push(x); ref.push_back(x); }
    std::sort(ref.begin(), ref.end());
    bool ok = true;
    for (int i = 0; i < 500; ++i) { if (h.top() != ref[i]) { ok = false; break; } h.pop(); }
    check(ok && h.empty(), "push/pop sorted");
    int arr[] = {5, 3, 9, 1, 7};
    mystl::CompleteHeap<int> h2;
    h2.build(arr, arr + 5);
    int expect[] = {1, 3, 5, 7, 9};
    ok = true;
    for (int i = 0; i < 5; ++i) { if (h2.top() != expect[i]) { ok = false; break; } h2.pop(); }
    check(ok, "build()");
    // 自定义比较器：大顶堆
    struct Greater { bool operator()(int a, int b) const { return a > b; } };
    mystl::CompleteHeap<int, Greater> h3;
    h3.push(3); h3.push(9); h3.push(5);
    check(h3.top() == 9, "custom comparator");
}

static void test_leftist_heap() {
    std::printf("[test] LeftistHeap\n");
    mystl::LeftistHeap<int> h;
    std::mt19937 rng(11);
    std::vector<int> ref;
    for (int i = 0; i < 300; ++i) { int x = static_cast<int>(rng() % 1000); h.push(x); ref.push_back(x); }
    std::sort(ref.begin(), ref.end());
    bool ok = true;
    for (std::size_t i = 0; i < ref.size(); ++i) { if (h.top() != ref[i]) { ok = false; break; } h.pop(); }
    check(ok && h.empty(), "push/pop sorted");

    mystl::LeftistHeap<int> a, b;
    for (int i = 0; i < 50; ++i) { a.push(2 * i); b.push(2 * i + 1); }
    a.mergeFrom(b);
    check(a.size() == 100 && b.empty(), "mergeFrom");
    ok = true;
    for (int i = 0; i < 100; ++i) { if (a.top() != i) { ok = false; break; } a.pop(); }
    check(ok, "merged order");
}

static void test_bst() {
    std::printf("[test] BST\n");
    mystl::BST<int> t;
    std::mt19937 rng(9);
    std::set<int> ref;
    for (int i = 0; i < 800; ++i) {
        int x = static_cast<int>(rng() % 500);
        bool a = t.insert(x), b = ref.insert(x).second;
        if (a != b) { check(false, "BST insert result mismatch"); return; }
    }
    check(t.size() == ref.size(), "size");
    bool ok = true;
    for (int k : ref) if (!t.contains(k)) ok = false;
    check(ok, "contains all");
    check(!t.contains(-1) && !t.contains(1000), "contains absent");
    std::vector<int> got;
    t.inorder([&](const int& k) { got.push_back(k); });
    check(std::equal(ref.begin(), ref.end(), got.begin()), "inorder sorted");
    for (int k : ref) if (rng() % 2 == 0) { if (t.remove(k) != (ref.erase(k) > 0)) { ok = false; break; } }
    check(ok, "remove results");
    got.clear();
    t.inorder([&](const int& k) { got.push_back(k); });
    check(got.size() == ref.size() && std::equal(ref.begin(), ref.end(), got.begin()), "after remove inorder");
    check(t.minKey() == *ref.begin() && !t.remove(9999), "minKey / remove absent");
}

static void test_avl() {
    std::printf("[test] AVL\n");
    mystl::AVL<int> t;
    std::set<int> ref;
    for (int i = 1; i <= 3000; ++i) {
        int x = (i * 7919) % 3001; // 伪随机顺序
        if (t.insert(x) != ref.insert(x).second) { check(false, "insert result mismatch"); return; }
    }
    check(t.size() == ref.size(), "size");
    check(t.height() <= 2 * 12 && t.height() >= 11, "height logarithmic");
    std::vector<int> got;
    t.inorder([&](const int& k) { got.push_back(k); });
    check(std::equal(ref.begin(), ref.end(), got.begin()), "inorder sorted");
    bool ok = true;
    for (int i = 1; i <= 3000; i += 3) { bool a = t.remove(i), b = ref.erase(i) > 0; if (a != b) { ok = false; break; } }
    check(ok, "remove results");
    got.clear();
    t.inorder([&](const int& k) { got.push_back(k); });
    check(got.size() == ref.size() && std::equal(ref.begin(), ref.end(), got.begin()), "after remove inorder");
    check(!t.remove(999999), "remove absent");
}

static void test_splay() {
    std::printf("[test] SplayTree\n");
    mystl::SplayTree<int> t;
    std::set<int> ref;
    for (int i = 1; i <= 1500; ++i) {
        int x = (i * 733) % 2003;
        if (t.insert(x) != ref.insert(x).second) { check(false, "insert mismatch"); return; }
    }
    check(t.size() == ref.size(), "size");
    bool ok = true;
    for (int k : ref) if (!t.contains(k) || t.rootKey() != k) { ok = false; break; }
    check(ok, "contains + splay to root");
    std::vector<int> got;
    t.inorder([&](const int& k) { got.push_back(k); });
    check(std::equal(ref.begin(), ref.end(), got.begin()), "inorder sorted");
    for (int k : ref) if (k % 2 == 0) { if (t.remove(k) != (ref.erase(k) > 0)) { ok = false; break; } }
    check(ok, "remove");
    got.clear();
    t.inorder([&](const int& k) { got.push_back(k); });
    check(got.size() == ref.size() && std::equal(ref.begin(), ref.end(), got.begin()), "after remove inorder");
    check(!t.remove(424242) && !t.contains(424242), "absent");
}

static void test_rbtree() {
    std::printf("[test] RBTree\n");
    mystl::RBTree<int> t;
    std::set<int> ref;
    std::mt19937 rng(12345);
    for (int i = 0; i < 3000; ++i) {
        int x = static_cast<int>(rng() % 4000);
        if (t.insert(x) != ref.insert(x).second) { check(false, "insert mismatch"); return; }
        if (i % 500 == 0 && !t.validate()) { check(false, "RB invariants after insert"); return; }
    }
    check(t.size() == ref.size(), "size");
    check(t.validate(), "RB invariants after inserts");
    std::vector<int> got;
    t.inorder([&](const int& k) { got.push_back(k); });
    check(got.size() == ref.size() && std::equal(ref.begin(), ref.end(), got.begin()), "inorder sorted");
    while (!ref.empty() && ref.size() > 1000) {
        int k = *ref.begin();
        ref.erase(ref.begin());
        if (!t.remove(k)) { check(false, "remove existing failed"); return; }
    }
    check(t.size() == ref.size(), "size after removes");
    check(t.validate(), "RB invariants after removes");
    got.clear();
    t.inorder([&](const int& k) { got.push_back(k); });
    check(got.size() == ref.size() && std::equal(ref.begin(), ref.end(), got.begin()), "inorder after removes");
    // 删空
    for (int k : ref) t.remove(k);
    check(t.empty() && t.validate() && !t.remove(1), "empty tree");
}

static void test_btree() {
    std::printf("[test] BTree\n");
    mystl::BTree<int, IntLess, 2> t; // 最小度数 2：结点 1~3 个关键字
    std::set<int> ref;
    std::mt19937 rng(77);
    for (int i = 0; i < 1200; ++i) {
        int x = static_cast<int>(rng() % 2000);
        if (t.insert(x) != ref.insert(x).second) { check(false, "insert mismatch"); return; }
    }
    check(t.size() == ref.size(), "size");
    bool ok = true;
    for (int k : ref) if (!t.contains(k)) { ok = false; break; }
    check(ok, "contains all");
    check(!t.contains(-5) && !t.contains(5000), "contains absent");
    std::vector<int> got;
    t.inorder([&](const int& k) { got.push_back(k); });
    check(got.size() == ref.size() && std::equal(ref.begin(), ref.end(), got.begin()), "inorder sorted");
    check(t.height() >= 4 && t.height() <= 10, "height for 1200 keys, t=2");
}

static void test_hash() {
    std::printf("[test] HashTable\n");
    mystl::HashTable<int, int> h;
    for (int i = 0; i < 500; ++i) h.put(i, i * i);
    check(h.size() == 500, "put size");
    check(h.bucketCount() >= 250, "rehash grown");
    bool ok = true;
    for (int i = 0; i < 500; ++i) { int v; if (!h.get(i, v) || v != i * i) { ok = false; break; } }
    check(ok, "get all");
    int v;
    check(!h.get(999, v), "get absent");
    check(!h.put(10, 111) && h.get(10, v) && v == 111, "update existing");
    for (int i = 0; i < 250; ++i) if (!h.erase(i)) { ok = false; break; }
    check(ok && h.size() == 250 && !h.contains(0) && h.contains(250), "erase");
    mystl::HashTable<std::string, int> hs;
    hs.put("alpha", 1); hs.put("beta", 2); hs.put("gamma", 3);
    check(hs.size() == 3 && hs.get("beta", v) && v == 2 && !hs.contains("delta"), "string keys");
}

static void test_skiplist() {
    std::printf("[test] SkipList\n");
    mystl::SkipList<int, int> sl;
    std::set<int> ref;
    std::mt19937 rng(31);
    for (int i = 0; i < 1000; ++i) {
        int k = static_cast<int>(rng() % 5000);
        bool a = sl.insert(k, k * 2), b = ref.insert(k).second;
        if (a != b) { check(false, "insert mismatch"); return; }
    }
    check(sl.size() == ref.size(), "size");
    bool ok = true;
    for (int k : ref) { int v; if (!sl.find(k, v) || v != k * 2) { ok = false; break; } }
    check(ok, "find all");
    std::vector<int> got;
    sl.forEach([&](const int& k, int&) { got.push_back(k); });
    check(got.size() == ref.size() && std::equal(ref.begin(), ref.end(), got.begin()), "forEach sorted");
    check(sl.levelCount() > 1 && sl.levelCount() <= 24, "level > 1");
    std::size_t remain = 0;
    for (int k : ref) { if (k % 3 == 0) { sl.erase(k); } else { ++remain; } }
    got.clear();
    sl.forEach([&](const int& k, int&) { got.push_back(k); });
    check(sl.size() == got.size() && got.size() == remain, "erase size");
    bool ok2 = std::is_sorted(got.begin(), got.end());
    for (int k : got) if (k % 3 == 0) ok2 = false;
    for (int k : ref) {
        int tmpv;
        if (k % 3 != 0 && !sl.find(k, tmpv)) ok2 = false;
    }
    check(ok2, "erase leaves sorted set");
}

static void test_graph() {
    std::printf("[test] graph + bfs/dijkstra\n");
    // 0-1(2), 1-3(4), 0-2(1), 2-3(5), 3-4(1)
    mystl::MatrixGraph g(5);
    g.addEdge(0, 1, 2); g.addEdge(1, 3, 4); g.addEdge(0, 2, 1); g.addEdge(2, 3, 9); g.addEdge(3, 4, 1);
    mystl::vector<int> prev;
    int segs = -1;
    check(mystl::bfs_path(g, 0, 4, prev, segs) && segs == 3, "bfs segments");
    mystl::vector<int> path;
    mystl::build_path(prev, 0, 4, path);
    check(path.size() == 4 && path[0] == 0 && path[1] == 1 && path[2] == 3 && path[3] == 4, "bfs path");
    mystl::vector<long long> dist;
    long long best = -1;
    check(mystl::dijkstra(g, 0, 4, dist, prev, best) && best == 7, "dijkstra distance");
    mystl::build_path(prev, 0, 4, path);
    check(path.size() == 4 && path[1] == 1, "dijkstra path");
    check(!g.removeEdge(4, 0) && g.removeEdge(1, 3) && !g.hasEdge(1, 3) && !g.hasEdge(3, 1), "removeEdge both dirs");
    check(mystl::dijkstra(g, 0, 4, dist, prev, best) && best == 11, "dijkstra after close");
    check(!mystl::bfs_path(g, 0, 4, prev, segs) || segs == 3, "bfs after close");
    check(g.restoreEdge(3, 1) && g.hasEdge(1, 3) && !g.restoreEdge(1, 3), "restoreEdge");
    check(mystl::dijkstra(g, 0, 4, dist, prev, best) && best == 7, "dijkstra after restore");

    // 随机图：矩阵版 Dijkstra 与 邻接表+堆 版对照
    std::mt19937 rng(2024);
    int n = 40;
    mystl::MatrixGraph mg(n);
    mystl::ListGraph lg(n);
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (rng() % 5 == 0) {
                int w = 1 + static_cast<int>(rng() % 100);
                mg.addEdge(i, j, w);
                lg.addEdge(i, j, w);
            }
        }
    }
    bool ok = true;
    for (int t = 0; t < 50; ++t) {
        int s = static_cast<int>(rng() % n), e = static_cast<int>(rng() % n);
        mystl::vector<long long> d1, d2;
        mystl::vector<int> p1, p2;
        long long b1 = 0, b2 = 0;
        bool r1 = mystl::dijkstra(mg, s, e, d1, p1, b1);
        bool r2 = mystl::dijkstra_heap(lg, s, e, d2, p2, b2);
        if (r1 != r2 || (r1 && b1 != b2)) { ok = false; break; }
        if (r1) {
            mystl::vector<int> pa, pb;
            mystl::build_path(p1, s, e, pa);
            mystl::build_path(p2, s, e, pb);
            long long sum = 0;
            for (std::size_t i = 1; i < pa.size(); ++i) sum += mg.weight(pa[i - 1], pa[i]);
            if (sum != b1) { ok = false; break; }
        }
    }
    check(ok, "matrix dijkstra == heap dijkstra on random graph");
}

static void sort_case(const char* name, std::vector<int> a, void (*fn)(std::vector<int>&)) {
    std::vector<int> ref = a;
    std::sort(ref.begin(), ref.end());
    fn(a);
    std::ostringstream os;
    os << name << " n=" << a.size();
    check(a == ref, os.str().c_str());
}

static void run_insertion(std::vector<int>& a) { mystl::insertion_sort(a.begin(), a.end(), IntLess()); }
static void run_shell(std::vector<int>& a) { mystl::shell_sort(a.begin(), a.end(), IntLess()); }
static void run_quick(std::vector<int>& a) { mystl::quick_sort(a.begin(), a.end(), IntLess()); }
static void run_merge(std::vector<int>& a) { mystl::merge_sort(a.begin(), a.end(), IntLess()); }
static void run_heap(std::vector<int>& a) { mystl::heap_sort(a.begin(), a.end(), IntLess()); }

static void test_sorts() {
    std::printf("[test] sorts\n");
    void (*fns[])(std::vector<int>&) = {run_insertion, run_shell, run_quick, run_merge, run_heap};
    const char* names[] = {"insertion", "shell", "quick", "merge", "heap"};
    std::mt19937 rng(5);
    for (int f = 0; f < 5; ++f) {
        for (int n : {0, 1, 2, 3, 17, 100, 1000}) {
            std::vector<int> r(n);
            for (int& x : r) x = static_cast<int>(rng() % 50); // 大量重复键
            sort_case(names[f], r, fns[f]);
            std::vector<int> asc(n), desc(n), same(n, 7);
            for (int i = 0; i < n; ++i) asc[i] = i;
            for (int i = 0; i < n; ++i) desc[i] = n - i;
            sort_case(names[f], asc, fns[f]);
            sort_case(names[f], desc, fns[f]);
            sort_case(names[f], same, fns[f]);
        }
    }
    // 已有序列排序工具
    std::vector<int> a = {1, 2, 3};
    check(mystl::is_sorted(a.begin(), a.end(), IntLess()), "is_sorted true");
    a = {1, 3, 2};
    check(!mystl::is_sorted(a.begin(), a.end(), IntLess()), "is_sorted false");
}

int main() {
    test_vector();
    test_list();
    test_stack_queue();
    test_bitmap();
    test_bintree();
    test_heap();
    test_leftist_heap();
    test_bst();
    test_avl();
    test_splay();
    test_rbtree();
    test_btree();
    test_hash();
    test_skiplist();
    test_graph();
    test_sorts();
    std::printf("\n==== selftest: %d passed, %d failed ====\n", g_pass, g_fail);
    if (g_fail == 0) std::printf("ALL PASS\n");
    return g_fail == 0 ? 0 : 1;
}
