#pragma once
// mystl::BST —— 二叉搜索树（结点池 + 空闲链表回收；不含重复关键字）
#include <cstddef>
#include "my_vector.h"
#include "my_stack.h"
#include "my_heap.h"

namespace mystl {

template <class K, class Compare = Less<K> >
class BST {
    struct Node {
        K key;
        int left;
        int right;
        int parent;
    };

public:
    BST() : nodes_(), free_(), root_(-1), size_(0), cmp_() {}

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear() { nodes_.clear(); free_.clear(); root_ = -1; size_ = 0; }

    bool contains(const K& k) const {
        int cur = root_;
        while (cur != -1) {
            if (cmp_(k, nodes_[cur].key)) cur = nodes_[cur].left;
            else if (cmp_(nodes_[cur].key, k)) cur = nodes_[cur].right;
            else return true;
        }
        return false;
    }

    // 插入：关键字已存在时返回 false
    bool insert(const K& k) {
        if (root_ == -1) { root_ = newNode(k); ++size_; return true; }
        int cur = root_, par = -1;
        while (cur != -1) {
            par = cur;
            if (cmp_(k, nodes_[cur].key)) cur = nodes_[cur].left;
            else if (cmp_(nodes_[cur].key, k)) cur = nodes_[cur].right;
            else return false;
        }
        int n = newNode(k);
        nodes_[n].parent = par;
        if (cmp_(k, nodes_[par].key)) nodes_[par].left = n;
        else nodes_[par].right = n;
        ++size_;
        return true;
    }

    // 删除：用后继结点替换后回收被删结点
    bool remove(const K& k) {
        int cur = root_;
        while (cur != -1) {
            if (cmp_(k, nodes_[cur].key)) cur = nodes_[cur].left;
            else if (cmp_(nodes_[cur].key, k)) cur = nodes_[cur].right;
            else break;
        }
        if (cur == -1) return false;
        removeNode(cur);
        --size_;
        return true;
    }

    const K& minKey() const {
        int cur = root_;
        while (nodes_[cur].left != -1) cur = nodes_[cur].left;
        return nodes_[cur].key;
    }

    // 中序遍历（升序）回调 fn(const K&)
    template <class Fn>
    void inorder(Fn fn) const {
        Stack<int> st;
        int cur = root_;
        while (cur != -1 || !st.empty()) {
            while (cur != -1) { st.push(cur); cur = nodes_[cur].left; }
            cur = st.top();
            st.pop();
            fn(nodes_[cur].key);
            cur = nodes_[cur].right;
        }
    }

private:
    int newNode(const K& k) {
        int idx;
        if (!free_.empty()) { idx = free_.back(); free_.pop_back(); }
        else { idx = static_cast<int>(nodes_.size()); nodes_.push_back(Node()); }
        nodes_[idx].key = k;
        nodes_[idx].left = nodes_[idx].right = nodes_[idx].parent = -1;
        return idx;
    }
    void freeNode(int i) { free_.push_back(i); }
    void removeNode(int z) {
        if (nodes_[z].left != -1 && nodes_[z].right != -1) {
            int y = nodes_[z].right;
            while (nodes_[y].left != -1) y = nodes_[y].left;
            nodes_[z].key = nodes_[y].key;
            z = y;
        }
        int child = nodes_[z].left != -1 ? nodes_[z].left : nodes_[z].right;
        int par = nodes_[z].parent;
        if (child != -1) nodes_[child].parent = par;
        if (par == -1) root_ = child;
        else if (nodes_[par].left == z) nodes_[par].left = child;
        else nodes_[par].right = child;
        freeNode(z);
    }

    vector<Node> nodes_;
    vector<int> free_;
    int root_;
    std::size_t size_;
    Compare cmp_;
};

} // namespace mystl
