#pragma once
// mystl::RBTree —— 红黑树（CLRS 风格：哨兵 nil、插入/删除修复、旋转）
// 性质：根黑、叶(nil)黑、红结点孩子黑、任一结点到叶的黑高相同。
#include <cstddef>
#include "my_stack.h"
#include "my_heap.h"

namespace mystl {

template <class K, class Compare = Less<K> >
class RBTree {
    struct Node {
        K key;
        bool red;
        Node* left;
        Node* right;
        Node* parent;
        Node() : key(), red(false), left(nullptr), right(nullptr), parent(nullptr) {}
        explicit Node(const K& k) : key(k), red(true), left(nullptr), right(nullptr), parent(nullptr) {}
    };

public:
    RBTree() : root_(nullptr), nil_(nullptr), size_(0), cmp_() {
        nil_ = new Node();
        nil_->red = false;
        nil_->left = nil_->right = nil_->parent = nil_;
        root_ = nil_;
    }
    ~RBTree() {
        destroy(root_);
        delete nil_;
    }
    RBTree(const RBTree&) = delete;
    RBTree& operator=(const RBTree&) = delete;

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear() { destroy(root_); root_ = nil_; size_ = 0; }

    bool contains(const K& k) const { return findNode(k) != nil_; }

    bool insert(const K& k) {
        Node* y = nil_;
        Node* x = root_;
        while (x != nil_) {
            y = x;
            if (cmp_(k, x->key)) x = x->left;
            else if (cmp_(x->key, k)) x = x->right;
            else return false; // 关键字已存在
        }
        Node* z = new Node(k);
        z->left = z->right = z->parent = nil_;
        z->parent = y;
        if (y == nil_) root_ = z;
        else if (cmp_(k, y->key)) y->left = z;
        else y->right = z;
        insertFixup(z);
        ++size_;
        return true;
    }

    bool remove(const K& k) {
        Node* z = findNode(k);
        if (z == nil_) return false;
        Node* y = z;
        bool yRed = y->red;
        Node* x;
        if (z->left == nil_) { x = z->right; transplant(z, z->right); }
        else if (z->right == nil_) { x = z->left; transplant(z, z->left); }
        else {
            y = minimum(z->right);
            yRed = y->red;
            x = y->right;
            if (y->parent == z) {
                x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->red = z->red;
        }
        if (!yRed) deleteFixup(x);
        nil_->parent = nil_;
        delete z;
        --size_;
        return true;
    }

    // 中序遍历（升序）回调 fn(const K&)
    template <class Fn>
    void inorder(Fn fn) const {
        Stack<Node*> st;
        Node* cur = root_;
        while (cur != nil_ || !st.empty()) {
            while (cur != nil_) { st.push(cur); cur = cur->left; }
            cur = st.top();
            st.pop();
            fn(cur->key);
            cur = cur->right;
        }
    }

    // 校验红黑性质与二叉搜索性质（自检用）
    bool validate() const {
        if (nil_->red) return false;
        if (root_ != nil_ && root_->red) return false;
        bool ok = true;
        validateNode(root_, ok);
        return ok;
    }

private:
    Node* findNode(const K& k) const {
        Node* x = root_;
        while (x != nil_) {
            if (cmp_(k, x->key)) x = x->left;
            else if (cmp_(x->key, k)) x = x->right;
            else return x;
        }
        return nil_;
    }
    Node* minimum(Node* x) const {
        while (x->left != nil_) x = x->left;
        return x;
    }
    void transplant(Node* u, Node* v) {
        if (u->parent == nil_) root_ = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        v->parent = u->parent;
    }
    void leftRotate(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if (y->left != nil_) y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == nil_) root_ = y;
        else if (x == x->parent->left) x->parent->left = y;
        else x->parent->right = y;
        y->left = x;
        x->parent = y;
    }
    void rightRotate(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        if (x->right != nil_) x->right->parent = y;
        x->parent = y->parent;
        if (y->parent == nil_) root_ = x;
        else if (y == y->parent->right) y->parent->right = x;
        else y->parent->left = x;
        x->right = y;
        y->parent = x;
    }
    void insertFixup(Node* z) {
        while (z->parent->red) {
            if (z->parent == z->parent->parent->left) {
                Node* y = z->parent->parent->right;
                if (y->red) {
                    z->parent->red = false; y->red = false; z->parent->parent->red = true;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) { z = z->parent; leftRotate(z); }
                    z->parent->red = false;
                    z->parent->parent->red = true;
                    rightRotate(z->parent->parent);
                }
            } else {
                Node* y = z->parent->parent->left;
                if (y->red) {
                    z->parent->red = false; y->red = false; z->parent->parent->red = true;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) { z = z->parent; rightRotate(z); }
                    z->parent->red = false;
                    z->parent->parent->red = true;
                    leftRotate(z->parent->parent);
                }
            }
        }
        root_->red = false;
    }
    void deleteFixup(Node* x) {
        while (x != root_ && !x->red) {
            if (x == x->parent->left) {
                Node* w = x->parent->right;
                if (w->red) {
                    w->red = false; x->parent->red = true; leftRotate(x->parent); w = x->parent->right;
                }
                if (!w->left->red && !w->right->red) {
                    w->red = true; x = x->parent;
                } else {
                    if (!w->right->red) { w->left->red = false; w->red = true; rightRotate(w); w = x->parent->right; }
                    w->red = x->parent->red; x->parent->red = false; w->right->red = false;
                    leftRotate(x->parent);
                    x = root_;
                }
            } else {
                Node* w = x->parent->left;
                if (w->red) {
                    w->red = false; x->parent->red = true; rightRotate(x->parent); w = x->parent->left;
                }
                if (!w->right->red && !w->left->red) {
                    w->red = true; x = x->parent;
                } else {
                    if (!w->left->red) { w->right->red = false; w->red = true; leftRotate(w); w = x->parent->left; }
                    w->red = x->parent->red; x->parent->red = false; w->left->red = false;
                    rightRotate(x->parent);
                    x = root_;
                }
            }
        }
        x->red = false;
    }
    int validateNode(Node* n, bool& ok) const {
        if (n == nil_) return 1;
        if (n->red && (n->left->red || n->right->red)) ok = false;
        if (n->left != nil_ && !cmp_(n->left->key, n->key)) ok = false;
        if (n->right != nil_ && !cmp_(n->key, n->right->key)) ok = false;
        int l = validateNode(n->left, ok);
        int r = validateNode(n->right, ok);
        if (l != r) ok = false;
        return l + (n->red ? 0 : 1);
    }
    void destroy(Node* n) {
        if (n == nil_) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    Node* root_;
    Node* nil_;
    std::size_t size_;
    Compare cmp_;
};

} // namespace mystl
