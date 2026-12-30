#pragma once
// mystl::SplayTree —— 伸展树（自底向上访问后伸展；自顶向下 zig-zig/zig-zag 实现）
// 插入、查找、删除后均把最后访问的结点旋转到根。
#include <cstddef>
#include "my_stack.h"
#include "my_heap.h"

namespace mystl {

template <class K, class Compare = Less<K> >
class SplayTree {
    struct Node {
        K key;
        Node* left;
        Node* right;
        Node() : key(), left(nullptr), right(nullptr) {}
        explicit Node(const K& k) : key(k), left(nullptr), right(nullptr) {}
    };

public:
    SplayTree() : root_(nullptr), size_(0), cmp_() {}
    ~SplayTree() { clear(); }
    SplayTree(const SplayTree&) = delete;
    SplayTree& operator=(const SplayTree&) = delete;

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear() { destroy(root_); root_ = nullptr; size_ = 0; }

    const K& rootKey() const { return root_->key; }

    bool contains(const K& k) {
        root_ = splay(root_, k);
        return root_ && !cmp_(k, root_->key) && !cmp_(root_->key, k);
    }
    bool insert(const K& k) {
        root_ = splay(root_, k);
        if (root_ && !cmp_(k, root_->key) && !cmp_(root_->key, k)) return false;
        Node* n = new Node(k);
        if (!root_) { root_ = n; }
        else if (cmp_(k, root_->key)) {
            n->left = root_->left;
            n->right = root_;
            root_->left = nullptr;
            root_ = n;
        } else {
            n->right = root_->right;
            n->left = root_;
            root_->right = nullptr;
            root_ = n;
        }
        ++size_;
        return true;
    }
    bool remove(const K& k) {
        root_ = splay(root_, k);
        if (!root_ || cmp_(k, root_->key) || cmp_(root_->key, k)) return false;
        Node* old = root_;
        if (!root_->left) {
            root_ = root_->right;
        } else {
            Node* l = root_->left;
            root_ = splay(l, k); // 左子树全部 < k，k 会把其中最大者带到根
            root_->right = old->right;
        }
        delete old;
        --size_;
        return true;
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
    // 自顶向下伸展：返回新的根
    Node* splay(Node* t, const K& k) {
        if (!t) return nullptr;
        Node header;
        Node* leftMax = &header;   // 左树（键 < k）右链末端
        Node* rightMin = &header;  // 右树（键 > k）左链末端
        while (true) {
            if (cmp_(k, t->key)) {
                if (!t->left) break;
                if (cmp_(k, t->left->key)) { // zig-zig（右旋）
                    Node* tmp = t->left;
                    t->left = tmp->right;
                    tmp->right = t;
                    t = tmp;
                    if (!t->left) break;
                }
                rightMin->left = t; // 挂到右树
                rightMin = t;
                t = t->left;
            } else if (cmp_(t->key, k)) {
                if (!t->right) break;
                if (cmp_(t->right->key, k)) { // zig-zig（左旋）
                    Node* tmp = t->right;
                    t->right = tmp->left;
                    tmp->left = t;
                    t = tmp;
                    if (!t->right) break;
                }
                leftMax->right = t; // 挂到左树
                leftMax = t;
                t = t->right;
            } else {
                break;
            }
        }
        leftMax->right = t->left;
        rightMin->left = t->right;
        t->left = header.right;
        t->right = header.left;
        return t;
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
