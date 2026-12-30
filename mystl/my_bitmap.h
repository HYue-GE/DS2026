#pragma once
// mystl::Bitmap —— 位图，按位存取；支持追加位（Huffman 编码用）与 0/1 串输出
#include <cstddef>
#include <stdexcept>
#include <string>
#include "my_vector.h"

namespace mystl {

class Bitmap {
public:
    Bitmap() : words_(), bits_(0) {}
    explicit Bitmap(std::size_t n) : words_(), bits_(0) { resize(n); }

    // 设定总位数：新增区域清零，缩短时把超出 n 的位清零
    void resize(std::size_t n) {
        std::size_t nw = (n + 63) / 64;
        while (words_.size() < nw) words_.push_back(0ULL);
        if (nw > 0) {
            std::size_t rem = n % 64;
            if (rem != 0) words_[nw - 1] &= ((1ULL << rem) - 1ULL);
            for (std::size_t i = nw; i < words_.size(); ++i) words_[i] = 0ULL;
        }
        bits_ = n;
    }

    std::size_t size() const { return bits_; }
    bool empty() const { return bits_ == 0; }
    void clear() { words_.clear(); bits_ = 0; }

    void set(std::size_t i, bool v = true) {
        check(i);
        if (v) words_[i / 64] |= (1ULL << (i % 64));
        else words_[i / 64] &= ~(1ULL << (i % 64));
    }
    void reset(std::size_t i) { check(i); words_[i / 64] &= ~(1ULL << (i % 64)); }
    bool test(std::size_t i) const { check(i); return (words_[i / 64] >> (i % 64)) & 1ULL; }

    // 在末尾追加一位
    void pushBit(bool v) {
        if (bits_ % 64 == 0) words_.push_back(0ULL);
        if (v) words_[bits_ / 64] |= (1ULL << (bits_ % 64));
        ++bits_;
    }

    std::size_t count() const {
        std::size_t c = 0;
        for (std::size_t i = 0; i < words_.size(); ++i) {
            unsigned long long x = words_[i];
            while (x) { x &= (x - 1); ++c; }
        }
        return c;
    }

    // 前 bits_ 位按 0/1 字符串输出
    std::string toString() const {
        std::string s;
        s.reserve(bits_);
        for (std::size_t i = 0; i < bits_; ++i) {
            bool b = (words_[i / 64] >> (i % 64)) & 1ULL;
            s.push_back(b ? '1' : '0');
        }
        return s;
    }

private:
    void check(std::size_t i) const {
        if (i >= bits_) throw std::out_of_range("mystl::Bitmap index out of range");
    }

    vector<unsigned long long> words_;
    std::size_t bits_;
};

} // namespace mystl
