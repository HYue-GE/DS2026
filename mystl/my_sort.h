#pragma once
// mystl:: 排序算法族（统一接口：区间 [first, last) + 比较器 cmp，cmp(a,b)==true 表示 a 应排在 b 前）
//   insertion_sort  直接插入排序            O(n^2) 最坏，最好 O(n)，辅助 O(1)
//   shell_sort     希尔排序（Hibbard 增量 2^k-1）  约 O(n^1.5)，辅助 O(1)
//   quick_sort     快速排序（三数取中 + 三路划分，只递归短边）  平均 O(n log n)，栈 O(log n)
//   merge_sort     归并排序（稳定）           O(n log n)，辅助 O(n)
//   heap_sort      堆排序（原地大顶堆）        O(n log n)，辅助 O(1)
// 所有算法只通过元素赋值与 swap_values 搬移元素，便于统一统计比较/搬移次数。
#include <cstddef>
#include <iterator>
#include "my_heap.h" // Compare 默认值 Less

namespace mystl {

template <class T>
inline void swap_values(T& a, T& b) { T tmp = a; a = b; b = tmp; }

template <class It, class Compare>
bool is_sorted(It first, It last, Compare cmp) {
    if (last - first < 2) return true;
    for (It i = first + 1; i != last; ++i) {
        if (cmp(*i, *(i - 1))) return false;
    }
    return true;
}

// ---------- 直接插入排序 ----------
template <class It, class Compare>
void insertion_sort(It first, It last, Compare cmp) {
    if (last - first < 2) return;
    for (It i = first + 1; i != last; ++i) {
        auto key = *i;
        It j = i;
        while (j != first && cmp(key, *(j - 1))) { *j = *(j - 1); --j; }
        *j = key;
    }
}

// ---------- 希尔排序：Hibbard 增量 2^k-1 ----------
template <class It, class Compare>
void shell_sort(It first, It last, Compare cmp) {
    std::size_t n = static_cast<std::size_t>(last - first);
    if (n < 2) return;
    std::size_t h = 1;
    while (h < n) h = h * 2 + 1; // 找第一个 >= n 的 2^k-1
    h = (h - 1) / 2;             // 退到最大 < n 的 2^k-1
    while (h >= 1) {
        for (std::size_t i = h; i < n; ++i) {
            auto key = *(first + i);
            std::size_t j = i;
            while (j >= h && cmp(key, *(first + j - h))) {
                *(first + j) = *(first + j - h);
                j -= h;
            }
            *(first + j) = key;
        }
        if (h == 1) break;
        h = (h - 1) / 2;
    }
}

// ---------- 快速排序：三数取中 + 三路划分（对大量重复键不退化） ----------
template <class It, class Compare>
void quick_sort_range(It first, It last, Compare& cmp) {
    while (last - first > 16) {
        It mid = first + (last - first) / 2;
        It lastm = last - 1;
        // 三点排序：使 *first <= *mid <= *lastm
        if (cmp(*mid, *first)) swap_values(*mid, *first);
        if (cmp(*lastm, *mid)) {
            swap_values(*lastm, *mid);
            if (cmp(*mid, *first)) swap_values(*mid, *first);
        }
        auto pivot = *mid;
        It lt = first, i = first, gt = last - 1;
        while (i <= gt) {
            if (cmp(*i, pivot)) { swap_values(*lt, *i); ++lt; ++i; }
            else if (cmp(pivot, *i)) { swap_values(*i, *gt); --gt; }
            else ++i;
        }
        // [first, lt) < pivot ; [lt, gt+1) == pivot ; (gt, last) > pivot
        It rightBegin = gt + 1;
        if (lt - first < last - rightBegin) {
            quick_sort_range(first, lt, cmp);
            first = rightBegin;
        } else {
            quick_sort_range(rightBegin, last, cmp);
            last = lt;
        }
    }
    insertion_sort(first, last, cmp);
}

template <class It, class Compare>
void quick_sort(It first, It last, Compare cmp) {
    if (last - first < 2) return;
    quick_sort_range(first, last, cmp);
}

// ---------- 归并排序（自顶向下，稳定） ----------
template <class It, class T, class Compare>
void merge_sort_rec(It first, It last, T* tmp, Compare& cmp) {
    std::size_t n = static_cast<std::size_t>(last - first);
    if (n < 2) return;
    std::size_t m = n / 2;
    merge_sort_rec(first, first + m, tmp, cmp);
    merge_sort_rec(first + m, last, tmp, cmp);
    It l = first, le = first + m, r = first + m;
    T* p = tmp;
    while (l != le && r != last) {
        if (cmp(*r, *l)) { *p++ = *r++; } // 右侧严格小才先取，保证稳定
        else { *p++ = *l++; }
    }
    while (l != le) *p++ = *l++;
    while (r != last) *p++ = *r++;
    for (std::size_t i = 0; i < n; ++i) *(first + i) = tmp[i];
}

template <class It, class Compare>
void merge_sort(It first, It last, Compare cmp) {
    std::size_t n = static_cast<std::size_t>(last - first);
    if (n < 2) return;
    typedef typename std::iterator_traits<It>::value_type T;
    T* tmp = new T[n];
    merge_sort_rec(first, last, tmp, cmp);
    delete[] tmp;
}

// ---------- 堆排序（原地，大顶堆 → 升序） ----------
template <class It, class Compare>
void heap_sift_down(It first, std::size_t i, std::size_t n, Compare& cmp) {
    while (true) {
        std::size_t l = 2 * i + 1;
        if (l >= n) break;
        std::size_t big = l;
        if (l + 1 < n && cmp(first[l], first[l + 1])) big = l + 1;
        if (cmp(first[i], first[big])) { swap_values(first[i], first[big]); i = big; }
        else break;
    }
}

template <class It, class Compare>
void heap_sort(It first, It last, Compare cmp) {
    std::size_t n = static_cast<std::size_t>(last - first);
    if (n < 2) return;
    for (std::size_t i = n / 2; i-- > 0;) heap_sift_down(first, i, n, cmp);
    for (std::size_t end = n; end > 1; --end) {
        swap_values(first[0], first[end - 1]);
        heap_sift_down(first, 0, end - 1, cmp);
    }
}

} // namespace mystl
