#pragma once
// mystl::HashTable —— 链地址法散列表（桶数组 + 自编链表，装载因子 > 2 时倍增重散列）
#include <cstddef>
#include <string>
#include "my_vector.h"
#include "my_list.h"

namespace mystl {

template <class K>
struct Hash {
    std::size_t operator()(const K& k) const { return static_cast<std::size_t>(k) * 2654435761u; }
};

template <>
struct Hash<std::string> {
    std::size_t operator()(const std::string& s) const {
        std::size_t h = 1469598103934665603ULL;
        for (std::size_t i = 0; i < s.size(); ++i) {
            h ^= static_cast<unsigned char>(s[i]);
            h *= 1099511628211ULL;
        }
        return h;
    }
};

template <class K, class V, class HashFn = Hash<K> >
class HashTable {
    struct Entry {
        K key;
        V value;
    };

public:
    HashTable() : buckets_(8), size_(0), hash_() {}

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t bucketCount() const { return buckets_.size(); }
    void clear() { buckets_ = vector<list<Entry> >(8); size_ = 0; }

    // 插入或更新：新键返回 true，已存在则更新并返回 false
    bool put(const K& k, const V& v) {
        std::size_t idx = hash_(k) % buckets_.size();
        for (typename list<Entry>::iterator it = buckets_[idx].begin(); it != buckets_[idx].end(); ++it) {
            if (it->key == k) { it->value = v; return false; }
        }
        Entry e; e.key = k; e.value = v;
        buckets_[idx].push_back(e);
        ++size_;
        if (size_ > buckets_.size() * 2) rehash(buckets_.size() * 2);
        return true;
    }
    bool get(const K& k, V& out) const {
        std::size_t idx = hash_(k) % buckets_.size();
        for (typename list<Entry>::iterator it = buckets_[idx].begin(); it != buckets_[idx].end(); ++it) {
            if (it->key == k) { out = it->value; return true; }
        }
        return false;
    }
    bool erase(const K& k) {
        std::size_t idx = hash_(k) % buckets_.size();
        for (typename list<Entry>::iterator it = buckets_[idx].begin(); it != buckets_[idx].end(); ++it) {
            if (it->key == k) { buckets_[idx].erase(it); --size_; return true; }
        }
        return false;
    }
    bool contains(const K& k) const { V tmp; return get(k, tmp); }

private:
    void rehash(std::size_t newBuckets) {
        vector<list<Entry> > nb(newBuckets);
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            for (typename list<Entry>::iterator it = buckets_[i].begin(); it != buckets_[i].end(); ++it) {
                nb[hash_(it->key) % newBuckets].push_back(*it);
            }
        }
        buckets_ = std::move(nb);
    }

    vector<list<Entry> > buckets_;
    std::size_t size_;
    HashFn hash_;
};

} // namespace mystl
