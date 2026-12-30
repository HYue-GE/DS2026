#pragma once
// mystl::SkipList —— 跳表（有序字典；每层为有序链表，查找/插入/删除期望 O(log n)）
// 层数由固定种子的线性同余发生器决定，结果可复现。
#include <cstddef>
#include "my_heap.h"

namespace mystl {

template <class K, class V, class Compare = Less<K> >
class SkipList {
    static const int MAX_LEVEL = 24;

    struct Node {
        K key;
        V value;
        int level;
        Node** next;
        Node(const K& k, const V& v, int lv) : key(k), value(v), level(lv), next(new Node*[lv + 1]) {
            for (int i = 0; i <= lv; ++i) next[i] = nullptr;
        }
        ~Node() { delete[] next; }
    };

public:
    SkipList() : head_(new Node(K(), V(), MAX_LEVEL - 1)), level_(0), size_(0), cmp_(), rng_(20260101u) {}
    ~SkipList() { clear(); delete head_; }
    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    void clear() {
        Node* p = head_->next[0];
        while (p) {
            Node* q = p->next[0];
            delete p;
            p = q;
        }
        for (int i = 0; i < MAX_LEVEL; ++i) head_->next[i] = nullptr;
        level_ = 0;
        size_ = 0;
    }

    bool find(const K& k, V& out) const {
        Node* cur = head_;
        for (int i = level_; i >= 0; --i) {
            while (cur->next[i] && cmp_(cur->next[i]->key, k)) cur = cur->next[i];
        }
        cur = cur->next[0];
        if (cur && !cmp_(k, cur->key) && !cmp_(cur->key, k)) { out = cur->value; return true; }
        return false;
    }

    bool insert(const K& k, const V& v) {
        Node* update[MAX_LEVEL];
        Node* cur = head_;
        for (int i = level_; i >= 0; --i) {
            while (cur->next[i] && cmp_(cur->next[i]->key, k)) cur = cur->next[i];
            update[i] = cur;
        }
        cur = cur->next[0];
        if (cur && !cmp_(k, cur->key) && !cmp_(cur->key, k)) { cur->value = v; return false; }
        int lv = randomLevel();
        if (lv > level_) {
            for (int i = level_ + 1; i <= lv; ++i) update[i] = head_;
            level_ = lv;
        }
        Node* n = new Node(k, v, lv);
        for (int i = 0; i <= lv; ++i) {
            n->next[i] = update[i]->next[i];
            update[i]->next[i] = n;
        }
        ++size_;
        return true;
    }

    bool erase(const K& k) {
        Node* update[MAX_LEVEL];
        Node* cur = head_;
        for (int i = level_; i >= 0; --i) {
            while (cur->next[i] && cmp_(cur->next[i]->key, k)) cur = cur->next[i];
            update[i] = cur;
        }
        cur = cur->next[0];
        if (!cur || cmp_(k, cur->key) || cmp_(cur->key, k)) return false;
        for (int i = 0; i <= level_; ++i) {
            if (update[i]->next[i] == cur) update[i]->next[i] = cur->next[i];
        }
        delete cur;
        while (level_ > 0 && head_->next[level_] == nullptr) --level_;
        --size_;
        return true;
    }

    // 升序遍历回调 fn(const K&, V&)
    template <class Fn>
    void forEach(Fn fn) {
        for (Node* p = head_->next[0]; p; p = p->next[0]) fn(p->key, p->value);
    }

    // 当前层数（自检用）
    int levelCount() const { return level_ + 1; }

private:
    int randomLevel() {
        int lv = 0;
        while (lv < MAX_LEVEL - 1) {
            rng_ = rng_ * 1103515245u + 12345u;
            if ((rng_ >> 16) & 1u) ++lv;
            else break;
        }
        return lv;
    }

    Node* head_;
    int level_;
    std::size_t size_;
    Compare cmp_;
    unsigned rng_;
};

} // namespace mystl
