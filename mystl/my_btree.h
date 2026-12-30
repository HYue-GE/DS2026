#pragma once
// mystl::BTree —— B 树（最小度数 T，每个结点至多 2T-1 个关键字；插入时自顶向下分裂）
// 支持查找、插入、中序遍历；删除未实现（课程范围以外）。
#include <cstddef>
#include "my_vector.h"
#include "my_heap.h"

namespace mystl {

template <class K, class Compare = Less<K>, int T = 2>
class BTree {
    struct Node {
        bool leaf;
        vector<K> keys;
        vector<Node*> children;
        explicit Node(bool lf) : leaf(lf), keys(), children() {}
    };

public:
    BTree() : root_(nullptr), size_(0), cmp_() {}
    ~BTree() { clear(); }
    BTree(const BTree&) = delete;
    BTree& operator=(const BTree&) = delete;

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear() { destroy(root_); root_ = nullptr; size_ = 0; }

    int height() const {
        int h = 0;
        for (Node* x = root_; x != nullptr; x = x->leaf ? nullptr : x->children[0]) ++h;
        return h;
    }

    bool contains(const K& k) const {
        Node* x = root_;
        while (x) {
            int i = 0;
            while (i < static_cast<int>(x->keys.size()) && cmp_(x->keys[i], k)) ++i;
            if (i < static_cast<int>(x->keys.size()) && !cmp_(k, x->keys[i]) && !cmp_(x->keys[i], k)) return true;
            if (x->leaf) return false;
            x = x->children[i];
        }
        return false;
    }

    bool insert(const K& k) {
        if (!root_) {
            root_ = new Node(true);
            root_->keys.push_back(k);
            ++size_;
            return true;
        }
        if (static_cast<int>(root_->keys.size()) == 2 * T - 1) {
            Node* s = new Node(false);
            s->children.push_back(root_);
            splitChild(s, 0);
            root_ = s;
        }
        bool ok = insertNonFull(root_, k);
        if (ok) ++size_;
        return ok;
    }

    // 中序遍历（升序）回调 fn(const K&)
    template <class Fn>
    void inorder(Fn fn) const { inorderNode(root_, fn); }

private:
    void splitChild(Node* x, int i) {
        Node* y = x->children[i];
        Node* z = new Node(y->leaf);
        for (int j = T; j < 2 * T - 1; ++j) z->keys.push_back(y->keys[j]);
        if (!y->leaf) {
            for (int j = T; j < 2 * T; ++j) z->children.push_back(y->children[j]);
            y->children.resize(T);
        }
        K mid = y->keys[T - 1];
        y->keys.resize(T - 1);
        // 把 mid 插入 x->keys 的第 i 位
        x->keys.push_back(mid);
        for (int j = static_cast<int>(x->keys.size()) - 1; j > i; --j) x->keys[j] = x->keys[j - 1];
        x->keys[i] = mid;
        // 把 z 插入 x->children 的第 i+1 位
        x->children.push_back(z);
        for (int j = static_cast<int>(x->children.size()) - 1; j > i + 1; --j) x->children[j] = x->children[j - 1];
        x->children[i + 1] = z;
    }
    bool insertNonFull(Node* x, const K& k) {
        int i = static_cast<int>(x->keys.size()) - 1;
        if (x->leaf) {
            for (int j = 0; j <= i; ++j) if (!cmp_(x->keys[j], k) && !cmp_(k, x->keys[j])) return false;
            x->keys.push_back(k);
            while (i >= 0 && cmp_(k, x->keys[i])) { x->keys[i + 1] = x->keys[i]; --i; }
            x->keys[i + 1] = k;
            return true;
        }
        int idx = 0;
        int n = static_cast<int>(x->keys.size());
        while (idx < n && cmp_(x->keys[idx], k)) ++idx;
        if (idx < n && !cmp_(k, x->keys[idx]) && !cmp_(x->keys[idx], k)) return false;
        if (static_cast<int>(x->children[idx]->keys.size()) == 2 * T - 1) {
            splitChild(x, idx);
            if (cmp_(x->keys[idx], k)) ++idx;
            else if (!cmp_(k, x->keys[idx])) return false; // 等于分裂上来的中位关键字
        }
        return insertNonFull(x->children[idx], k);
    }
    template <class Fn>
    void inorderNode(Node* x, Fn& fn) const {
        if (!x) return;
        int n = static_cast<int>(x->keys.size());
        for (int i = 0; i < n; ++i) {
            if (!x->leaf) inorderNode(x->children[i], fn);
            fn(x->keys[i]);
        }
        if (!x->leaf) inorderNode(x->children[n], fn);
    }
    static void destroy(Node* x) {
        if (!x) return;
        for (Node* c : x->children) destroy(c);
        delete x;
    }

    Node* root_;
    std::size_t size_;
    Compare cmp_;
};

} // namespace mystl
