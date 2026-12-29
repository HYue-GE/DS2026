#pragma once
// mystl::vector —— 顺序表（动态数组）
// 约定：T 必须可默认构造、可拷贝赋值；扩容按 2 倍进行；迭代器为原始指针。
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <initializer_list>

namespace mystl {

template <class T>
class vector {
public:
    typedef T value_type;
    typedef T* iterator;
    typedef const T* const_iterator;
    typedef std::size_t size_type;

    vector() : data_(nullptr), size_(0), cap_(0) {}
    explicit vector(size_type n) : data_(nullptr), size_(0), cap_(0) { resize(n); }
    vector(size_type n, const T& val) : data_(nullptr), size_(0), cap_(0) {
        reserve(n);
        for (size_type i = 0; i < n; ++i) data_[i] = val;
        size_ = n;
    }
    vector(std::initializer_list<T> il) : data_(nullptr), size_(0), cap_(0) {
        reserve(il.size());
        for (const T& v : il) push_back(v);
    }
    vector(const vector& other) : data_(nullptr), size_(0), cap_(0) {
        reserve(other.size_);
        for (size_type i = 0; i < other.size_; ++i) data_[i] = other.data_[i];
        size_ = other.size_;
    }
    vector(vector&& other) noexcept : data_(other.data_), size_(other.size_), cap_(other.cap_) {
        other.data_ = nullptr; other.size_ = 0; other.cap_ = 0;
    }
    vector& operator=(const vector& other) {
        if (this != &other) {
            reserve(other.size_);
            for (size_type i = 0; i < other.size_; ++i) data_[i] = other.data_[i];
            size_ = other.size_;
        }
        return *this;
    }
    vector& operator=(vector&& other) noexcept {
        if (this != &other) {
            delete[] data_;
            data_ = other.data_; size_ = other.size_; cap_ = other.cap_;
            other.data_ = nullptr; other.size_ = 0; other.cap_ = 0;
        }
        return *this;
    }
    ~vector() { delete[] data_; }

    iterator begin() { return data_; }
    iterator end() { return data_ + size_; }
    const_iterator begin() const { return data_; }
    const_iterator end() const { return data_ + size_; }
    const_iterator cbegin() const { return data_; }
    const_iterator cend() const { return data_ + size_; }

    size_type size() const { return size_; }
    size_type capacity() const { return cap_; }
    bool empty() const { return size_ == 0; }
    T* data() { return data_; }
    const T* data() const { return data_; }

    T& operator[](size_type i) { return data_[i]; }
    const T& operator[](size_type i) const { return data_[i]; }
    T& at(size_type i) { if (i >= size_) throw std::out_of_range("mystl::vector::at"); return data_[i]; }
    const T& at(size_type i) const { if (i >= size_) throw std::out_of_range("mystl::vector::at"); return data_[i]; }
    T& front() { if (size_ == 0) throw std::out_of_range("mystl::vector::front"); return data_[0]; }
    const T& front() const { if (size_ == 0) throw std::out_of_range("mystl::vector::front"); return data_[0]; }
    T& back() { if (size_ == 0) throw std::out_of_range("mystl::vector::back"); return data_[size_ - 1]; }
    const T& back() const { if (size_ == 0) throw std::out_of_range("mystl::vector::back"); return data_[size_ - 1]; }

    void reserve(size_type n) {
        if (n > cap_) reallocate(n);
    }
    void resize(size_type n) {
        if (n > cap_) reallocate(n);
        if (n > size_) { T z = T(); for (size_type i = size_; i < n; ++i) data_[i] = z; }
        size_ = n;
    }
    void clear() { size_ = 0; }

    void push_back(const T& v) {
        if (size_ == cap_) reallocate(cap_ == 0 ? 8 : cap_ * 2);
        data_[size_++] = v;
    }
    void pop_back() {
        if (size_ == 0) throw std::out_of_range("mystl::vector::pop_back");
        --size_;
    }
    void swap(vector& other) noexcept {
        T* d = data_; data_ = other.data_; other.data_ = d;
        size_type s = size_; size_ = other.size_; other.size_ = s;
        size_type c = cap_; cap_ = other.cap_; other.cap_ = c;
    }

private:
    void reallocate(size_type newCap) {
        T* nd = new T[newCap];
        for (size_type i = 0; i < size_; ++i) nd[i] = data_[i];
        delete[] data_;
        data_ = nd;
        cap_ = newCap;
    }

    T* data_;
    size_type size_;
    size_type cap_;
};

} // namespace mystl
