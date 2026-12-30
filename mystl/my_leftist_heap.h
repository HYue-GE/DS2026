#pragma once
// mystl::LeftistHeap —— 左式堆（可合并堆，零路径长 npl 维护左倾性质）
// Compare(a, b) == true 表示 a 优先级高于 b（位于堆顶方向）。
#include <cstddef>
#include <stdexcept>
#include <utility>
#include "my_heap.h" // 复用 Less

namespace mystl {

template <class T, class Compare = Less<T> >
class LeftistHeap {
    struct Node {
        T value;
        int npl; // 零路径长：到最近空结点的最短路径
        Node* left;
        Node* right;
        explicit Node(const T& v) : value(v), npl(1), left(nullptr), right(nullptr) {}
    };

public:
    LeftistHeap() : root_(nullptr), cmp_(), size_(0) {}
    ~LeftistHeap() { clear(); }
    LeftistHeap(const LeftistHeap&) = delete;
    LeftistHeap& operator=(const LeftistHeap&) = delete;

    bool empty() const { return root_ == nullptr; }
    std::size_t size() const { return size_; }
    const T& top() const {
        if (!root_) throw std::out_of_range("mystl::LeftistHeap::top");
        return root_->value;
    }
    void push(const T& v) {
        root_ = merge(root_, new Node(v));
        ++size_;
    }
    void pop() {
        if (!root_) throw std::out_of_range("mystl::LeftistHeap::pop");
        Node* old = root_;
        root_ = merge(root_->left, root_->right);
        delete old;
        --size_;
    }
    void clear() { destroy(root_); root_ = nullptr; size_ = 0; }
    // 合并另一堆（other 被清空）
    void mergeFrom(LeftistHeap& other) {
        root_ = merge(root_, other.root_);
        size_ += other.size_;
        other.root_ = nullptr;
        other.size_ = 0;
    }

private:
    static int npl(Node* x) { return x ? x->npl : 0; }
    Node* merge(Node* a, Node* b) {
        if (!a) return b;
        if (!b) return a;
        if (cmp_(b->value, a->value)) { Node* t = a; a = b; b = t; }
        a->right = merge(a->right, b);
        if (npl(a->left) < npl(a->right)) { Node* t = a->left; a->left = a->right; a->right = t; }
        a->npl = npl(a->right) + 1;
        return a;
    }
    static void destroy(Node* x) {
        if (!x) return;
        destroy(x->left);
        destroy(x->right);
        delete x;
    }

    Node* root_;
    Compare cmp_;
    std::size_t size_;
};

} // namespace mystl
