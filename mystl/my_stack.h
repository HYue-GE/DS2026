#pragma once
// mystl::Stack —— 顺序栈（基于自编 vector）；mystl::LinkedStack —— 链式栈（基于自编 list）
#include <cstddef>
#include <stdexcept>
#include "my_vector.h"
#include "my_list.h"

namespace mystl {

template <class T>
class Stack {
public:
    Stack() : data_() {}
    void push(const T& v) { data_.push_back(v); }
    void pop() { if (data_.empty()) throw std::out_of_range("mystl::Stack::pop"); data_.pop_back(); }
    T& top() { if (data_.empty()) throw std::out_of_range("mystl::Stack::top"); return data_.back(); }
    const T& top() const { if (data_.empty()) throw std::out_of_range("mystl::Stack::top"); return data_.back(); }
    bool empty() const { return data_.empty(); }
    std::size_t size() const { return data_.size(); }
    void clear() { data_.clear(); }
    const T& at(std::size_t i) const { return data_[i]; } // 自底向顶第 i 个（便于打印栈内容）
private:
    vector<T> data_;
};

template <class T>
class LinkedStack {
public:
    LinkedStack() : data_() {}
    void push(const T& v) { data_.push_back(v); }
    void pop() { if (data_.empty()) throw std::out_of_range("mystl::LinkedStack::pop"); data_.pop_back(); }
    T& top() { if (data_.empty()) throw std::out_of_range("mystl::LinkedStack::top"); return data_.back(); }
    const T& top() const { if (data_.empty()) throw std::out_of_range("mystl::LinkedStack::top"); return data_.back(); }
    bool empty() const { return data_.empty(); }
    std::size_t size() const { return data_.size(); }
    void clear() { data_.clear(); }
private:
    list<T> data_;
};

} // namespace mystl
