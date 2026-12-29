#pragma once
// mystl::list —— 双向循环链表（带头尾哨兵）
#include <cstddef>
#include <stdexcept>

namespace mystl {

template <class T>
class list {
    struct Node {
        T value;
        Node* prev;
        Node* next;
    };

public:
    class iterator {
    public:
        iterator() : p_(nullptr) {}
        explicit iterator(Node* p) : p_(p) {}
        T& operator*() const { return p_->value; }
        T* operator->() const { return &p_->value; }
        iterator& operator++() { p_ = p_->next; return *this; }
        iterator operator++(int) { iterator t = *this; p_ = p_->next; return t; }
        iterator& operator--() { p_ = p_->prev; return *this; }
        bool operator==(const iterator& o) const { return p_ == o.p_; }
        bool operator!=(const iterator& o) const { return p_ != o.p_; }
        Node* raw() const { return p_; }
    private:
        Node* p_;
    };

    list() : head_(new Node{T(), nullptr, nullptr}), size_(0) {
        head_->prev = head_;
        head_->next = head_;
    }
    list(const list& other) : list() {
        for (Node* p = other.head_->next; p != other.head_; p = p->next) push_back(p->value);
    }
    list& operator=(const list& other) {
        if (this != &other) {
            clear();
            for (Node* p = other.head_->next; p != other.head_; p = p->next) push_back(p->value);
        }
        return *this;
    }
    list(list&&) = delete;
    list& operator=(list&&) = delete;
    ~list() { clear(); delete head_; }

    iterator begin() { return iterator(head_->next); }
    iterator end() { return iterator(head_); }
    iterator begin() const { return iterator(head_->next); }
    iterator end() const { return iterator(head_); }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear() {
        Node* p = head_->next;
        while (p != head_) { Node* q = p->next; delete p; p = q; }
        head_->next = head_->prev = head_;
        size_ = 0;
    }

    void push_back(const T& v) { insertAt(head_, v); }
    void push_front(const T& v) { insertAt(head_->next, v); }
    T& front() { if (empty()) throw std::out_of_range("mystl::list::front"); return head_->next->value; }
    T& back() { if (empty()) throw std::out_of_range("mystl::list::back"); return head_->prev->value; }
    void pop_front() { if (empty()) throw std::out_of_range("mystl::list::pop_front"); eraseNode(head_->next); }
    void pop_back() { if (empty()) throw std::out_of_range("mystl::list::pop_back"); eraseNode(head_->prev); }

    // 在 pos 之前插入，返回新元素位置
    iterator insert(iterator pos, const T& v) { return iterator(insertAt(pos.raw(), v)); }
    // 删除 pos，返回其后继
    iterator erase(iterator pos) {
        Node* nxt = pos.raw()->next;
        eraseNode(pos.raw());
        return iterator(nxt);
    }

private:
    Node* insertAt(Node* before, const T& v) {
        Node* n = new Node{v, before->prev, before};
        before->prev->next = n;
        before->prev = n;
        ++size_;
        return n;
    }
    void eraseNode(Node* n) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
        delete n;
        --size_;
    }

    Node* head_;
    std::size_t size_;
};

} // namespace mystl
