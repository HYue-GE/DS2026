#pragma once
// mystl::AVL —— 平衡二叉搜索树（LL / RR / LR / RL 旋转；插入与删除均重新平衡）
#include <cstddef>
#include "my_stack.h"
#include "my_heap.h"

namespace mystl {

template <class K, class Compare = Less<K> >
class AVL {
    struct Node {
        K key;
        int height;
        Node* left;
        Node* right;
        explicit Node(const K& k) : key(k), height(1), left(nullptr), right(nullptr) {}
    };

public:
    AVL() : root_(nullptr), size_(0), cmp_() {}
    ~AVL() { clear(); }
    AVL(const AVL&) = delete;
    AVL& operator=(const AVL&) = delete;

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    int height() const { return h(root_); }
    void clear() { destroy(root_); root_ = nullptr; size_ = 0; }

    bool contains(const K& k) const {
        Node* cur = root_;
        while (cur) {
            if (cmp_(k, cur->key)) cur = cur->left;
            else if (cmp_(cur->key, k)) cur = cur->right;
            else return true;
        }
        return false;
    }
    bool insert(const K& k) {
        bool ok = false;
        root_ = ins(root_, k, ok);
        if (ok) ++size_;
        return ok;
    }
    bool remove(const K& k) {
        bool ok = false;
        root_ = rem(root_, k, ok);
        if (ok) --size_;
        return ok;
    }

    // 中序遍历（升序）回调 fn(const K&)
    template <class Fn>
    void inorder(Fn fn) const {
        Stack<Node*> st;
        Node* cur = root_;
        while (cur || !st.empty()) {
            while (cur) { st.push(cur); cur = cur->left; }
            cur = st.top();
            st.pop();
            fn(cur->key);
            cur = cur->right;
        }
    }

private:
    static int h(Node* n) { return n ? n->height : 0; }
    static void upd(Node* n) { int hl = h(n->left), hr = h(n->right); n->height = (hl > hr ? hl : hr) + 1; }
    static Node* rotR(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        upd(y); upd(x);
        return x;
    }
    static Node* rotL(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        upd(x); upd(y);
        return y;
    }
    static Node* rebalance(Node* n) {
        upd(n);
        int bf = h(n->left) - h(n->right);
        if (bf > 1) {
            if (h(n->left->left) < h(n->left->right)) n->left = rotL(n->left);
            return rotR(n);
        }
        if (bf < -1) {
            if (h(n->right->right) < h(n->right->left)) n->right = rotR(n->right);
            return rotL(n);
        }
        return n;
    }
    Node* ins(Node* n, const K& k, bool& ok) {
        if (!n) { ok = true; return new Node(k); }
        if (cmp_(k, n->key)) n->left = ins(n->left, k, ok);
        else if (cmp_(n->key, k)) n->right = ins(n->right, k, ok);
        else { ok = false; return n; }
        return rebalance(n);
    }
    Node* rem(Node* n, const K& k, bool& ok) {
        if (!n) { ok = false; return nullptr; }
        if (cmp_(k, n->key)) n->left = rem(n->left, k, ok);
        else if (cmp_(n->key, k)) n->right = rem(n->right, k, ok);
        else {
            ok = true;
            if (n->left == nullptr || n->right == nullptr) {
                Node* child = n->left ? n->left : n->right;
                delete n;
                return child;
            }
            Node* s = n->right;
            while (s->left) s = s->left;
            n->key = s->key;
            bool dummy = false;
            n->right = rem(n->right, s->key, dummy);
        }
        return rebalance(n);
    }
    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    Node* root_;
    std::size_t size_;
    Compare cmp_;
};

} // namespace mystl
