#pragma once
// mystl::Queue —— 循环数组队列（队满自动扩容）
#include <cstddef>
#include <stdexcept>
#include "my_vector.h"

namespace mystl {

template <class T>
class Queue {
public:
    Queue() : buf_(), head_(0), count_(0) {}
    bool empty() const { return count_ == 0; }
    std::size_t size() const { return count_; }
    void clear() { head_ = 0; count_ = 0; }

    void push(const T& v) {
        if (count_ == buf_.size()) grow();
        std::size_t cap = buf_.size();
        buf_[(head_ + count_) % cap] = v;
        ++count_;
    }
    void pop() {
        if (count_ == 0) throw std::out_of_range("mystl::Queue::pop");
        head_ = (head_ + 1) % buf_.size();
        --count_;
    }
    T& front() { if (count_ == 0) throw std::out_of_range("mystl::Queue::front"); return buf_[head_]; }
    const T& front() const { if (count_ == 0) throw std::out_of_range("mystl::Queue::front"); return buf_[head_]; }
    T& back() {
        if (count_ == 0) throw std::out_of_range("mystl::Queue::back");
        return buf_[(head_ + count_ - 1) % buf_.size()];
    }

private:
    void grow() {
        std::size_t newCap = buf_.size() == 0 ? 8 : buf_.size() * 2;
        vector<T> nb(newCap);
        for (std::size_t i = 0; i < count_; ++i) nb[i] = buf_[(head_ + i) % buf_.size()];
        buf_ = std::move(nb);
        head_ = 0;
    }

    vector<T> buf_;
    std::size_t head_;
    std::size_t count_;
};

} // namespace mystl
