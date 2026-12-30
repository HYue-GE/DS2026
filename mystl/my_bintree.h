#pragma once
// mystl::BinTree —— 链式二叉树（结点存放在内部存储池中，用下标作"指针"）
// 下标 -1 表示空；支持前/中/后序遍历（迭代）、高度、结点数。
#include <cstddef>
#include <stdexcept>
#include <utility>
#include "my_vector.h"
#include "my_stack.h"

namespace mystl {

template <class T>
class BinTree {
public:
    struct Node {
        T value;
        int left;
        int right;
        int parent;
    };

    BinTree() : nodes_(), root_(-1) {}

    int addNode(const T& v) {
        Node n;
        n.value = v;
        n.left = n.right = n.parent = -1;
        nodes_.push_back(n);
        return static_cast<int>(nodes_.size()) - 1;
    }
    // 把 l、r 挂为 p 的左右孩子
    void attach(int p, int l, int r) {
        nodes_[p].left = l;
        nodes_[p].right = r;
        if (l != -1) nodes_[l].parent = p;
        if (r != -1) nodes_[r].parent = p;
    }
    // 单独设置某一侧孩子（按码表重建树时用）
    void setLeft(int p, int l) { nodes_[p].left = l; if (l != -1) nodes_[l].parent = p; }
    void setRight(int p, int r) { nodes_[p].right = r; if (r != -1) nodes_[r].parent = p; }

    int root() const { return root_; }
    void setRoot(int r) { root_ = r; if (r != -1) nodes_[r].parent = -1; }
    int nodeCount() const { return static_cast<int>(nodes_.size()); }
    bool empty() const { return nodes_.empty(); }

    int leftChild(int i) const { return nodes_[i].left; }
    int rightChild(int i) const { return nodes_[i].right; }
    int parent(int i) const { return nodes_[i].parent; }
    bool isLeaf(int i) const { return nodes_[i].left == -1 && nodes_[i].right == -1; }

    const T& value(int i) const { return nodes_[i].value; }
    T& value(int i) { return nodes_[i].value; }

    void clear() { nodes_.clear(); root_ = -1; }

    // 树高（单结点为 1，空树为 0），迭代实现
    int height() const {
        if (root_ == -1) return 0;
        int h = 0;
        Stack<std::pair<int, int> > st;
        st.push(std::make_pair(root_, 1));
        while (!st.empty()) {
            std::pair<int, int> cur = st.top();
            st.pop();
            if (cur.second > h) h = cur.second;
            if (nodes_[cur.first].left != -1) st.push(std::make_pair(nodes_[cur.first].left, cur.second + 1));
            if (nodes_[cur.first].right != -1) st.push(std::make_pair(nodes_[cur.first].right, cur.second + 1));
        }
        return h;
    }

    // 前序遍历：根 左 右
    template <class Fn>
    void preorder(int start, Fn fn) const {
        if (start == -1) return;
        Stack<int> st;
        st.push(start);
        while (!st.empty()) {
            int u = st.top();
            st.pop();
            fn(u, nodes_[u].value);
            if (nodes_[u].right != -1) st.push(nodes_[u].right);
            if (nodes_[u].left != -1) st.push(nodes_[u].left);
        }
    }
    // 中序遍历：左 根 右
    template <class Fn>
    void inorder(int start, Fn fn) const {
        Stack<int> st;
        int u = start;
        while (u != -1 || !st.empty()) {
            while (u != -1) { st.push(u); u = nodes_[u].left; }
            u = st.top();
            st.pop();
            fn(u, nodes_[u].value);
            u = nodes_[u].right;
        }
    }
    // 后序遍历：左 右 根
    template <class Fn>
    void postorder(int start, Fn fn) const {
        if (start == -1) return;
        Stack<std::pair<int, bool> > st;
        st.push(std::make_pair(start, false));
        while (!st.empty()) {
            std::pair<int, bool> cur = st.top();
            st.pop();
            int u = cur.first;
            if (cur.second) { fn(u, nodes_[u].value); continue; }
            st.push(std::make_pair(u, true));
            if (nodes_[u].right != -1) st.push(std::make_pair(nodes_[u].right, false));
            if (nodes_[u].left != -1) st.push(std::make_pair(nodes_[u].left, false));
        }
    }

private:
    vector<Node> nodes_;
    int root_;
};

} // namespace mystl
