#pragma once
// mystl::CompleteHeap —— 完全二叉堆（数组实现）
// Compare(a, b) == true 表示 a 的优先级高于 b（a 应更靠近堆顶）→ 默认 Less 得到小顶堆。
#include <cstddef>
#include <stdexcept>
#include "my_vector.h"

namespace mystl {

template <class T>
struct Less {
    bool operator()(const T& a, const T& b) const { return a < b; }
};

template <class T, class Compare = Less<T> >
class CompleteHeap {
public:
    CompleteHeap() : data_(), cmp_() {}
    explicit CompleteHeap(const Compare& cmp) : data_(), cmp_(cmp) {}

    // 由任意区间建堆：O(n)
    template <class It>
    void build(It first, It last) {
        data_.clear();
        for (; first != last; ++first) data_.push_back(*first);
        for (std::size_t i = data_.size() / 2; i-- > 0;) siftDown(i);
    }

    void push(const T& v) {
        data_.push_back(v);
        siftUp(data_.size() - 1);
    }
    void pop() {
        if (data_.empty()) throw std::out_of_range("mystl::CompleteHeap::pop");
        data_[0] = data_.back();
        data_.pop_back();
        if (!data_.empty()) siftDown(0);
    }
    const T& top() const {
        if (data_.empty()) throw std::out_of_range("mystl::CompleteHeap::top");
        return data_[0];
    }
    bool empty() const { return data_.empty(); }
    std::size_t size() const { return data_.size(); }
    void clear() { data_.clear(); }
    void reserve(std::size_t n) { data_.reserve(n); }
    const T& at(std::size_t i) const { return data_[i]; } // 堆数组（层序）第 i 项

private:
    void siftUp(std::size_t i) {
        while (i > 0) {
            std::size_t p = (i - 1) / 2;
            if (cmp_(data_[i], data_[p])) { swapAt(i, p); i = p; }
            else break;
        }
    }
    void siftDown(std::size_t i) {
        std::size_t n = data_.size();
        while (true) {
            std::size_t l = 2 * i + 1, best = i;
            if (l < n && cmp_(data_[l], data_[best])) best = l;
            if (l + 1 < n && cmp_(data_[l + 1], data_[best])) best = l + 1;
            if (best == i) break;
            swapAt(i, best);
            i = best;
        }
    }
    void swapAt(std::size_t i, std::size_t j) {
        T tmp = data_[i];
        data_[i] = data_[j];
        data_[j] = tmp;
    }

    vector<T> data_;
    Compare cmp_;
};

} // namespace mystl
