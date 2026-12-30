// exp2 Huffman 文本编解码 —— 自编二叉树 BinTree + 完全二叉堆 CompleteHeap + 位图 Bitmap
// 用法：
//   exp2                                   内置演示（aaabbc / aaaa / 空语料 / 未收录字母 / Avalon / training 语料）
//   exp2 <语料.txt> <待编码文本.txt>        按语料统计建树，编码文本文件第一行并回验
//   exp2 --freq <avalon_frequencies.txt> "<文本>"   用 26 行频数建树，编码字面量文本
//   exp2 --save <语料.txt> <码表.txt>        建树并把码表写入文件（选做）
//   exp2 --load <码表.txt> "<文本>"          读回码表，编码并解码（选做）
//   exp2 --decode <码表.txt> <位串.txt>      读回码表，解码位串文件（选做：处理截断/非法字符）
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "mystl/my_bintree.h"
#include "mystl/my_heap.h"
#include "mystl/my_bitmap.h"
#include "mystl/my_vector.h"

using mystl::BinTree;
using mystl::Bitmap;
using mystl::CompleteHeap;
using mystl::vector;

namespace {

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
}

bool isLetter(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
char toLower(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }

const int ALPHA = 26;

struct HNode {
    int freq;
    char ch; // 内部结点为 0
};

// 优先队列元素：weight 小的优先；并列时 order 小（先生成）的优先
struct HeapItem {
    int weight;
    int order;
    int node;
};

struct HeapCmp {
    bool operator()(const HeapItem& a, const HeapItem& b) const {
        if (a.weight != b.weight) return a.weight < b.weight;
        return a.order < b.order;
    }
};

class Huffman {
public:
    struct Entry {
        int freq;
        bool present;
        std::string code;
        Entry() : freq(0), present(false), code() {}
    };

    Huffman() : tree_(), root_(-1), leaves_(0), total_(0) {}

    // 按 26 个字母频数建树；全 0 时返回 false 并给出原因
    bool build(const int freq[ALPHA], std::string& err) {
        reset();
        for (int c = 0; c < ALPHA; ++c) {
            table_[c].freq = freq[c];
            table_[c].present = freq[c] > 0;
            total_ += freq[c];
        }
        if (total_ == 0) {
            err = "语料为空（没有任何 A–Z 字母），无法建树";
            return false;
        }
        CompleteHeap<HeapItem, HeapCmp> pq;
        int order = 0;
        for (int c = 0; c < ALPHA; ++c) {
            if (freq[c] > 0) {
                HNode n;
                n.freq = freq[c];
                n.ch = static_cast<char>('a' + c);
                int idx = tree_.addNode(n);
                HeapItem it;
                it.weight = freq[c];
                it.order = order++;
                it.node = idx;
                pq.push(it);
                ++leaves_;
            }
        }
        while (pq.size() > 1) {
            HeapItem a = pq.top();
            pq.pop();
            HeapItem b = pq.top();
            pq.pop();
            HNode p;
            p.freq = a.weight + b.weight;
            p.ch = 0;
            int idx = tree_.addNode(p);
            tree_.attach(idx, a.node, b.node); // 左孩子 0，右孩子 1
            HeapItem it;
            it.weight = p.freq;
            it.order = order++;
            it.node = idx;
            pq.push(it);
        }
        root_ = pq.top().node;
        tree_.setRoot(root_);
        if (leaves_ == 1) {
            // 单字母语料：约定该字母编码为 "0"（长度 1）
            for (int c = 0; c < ALPHA; ++c) if (table_[c].present) table_[c].code = "0";
        } else {
            genCodes(root_, "");
        }
        return true;
    }

    // 统计文本中 A–Z（统一小写）的频数
    static void countLetters(const std::string& text, int freq[ALPHA]) {
        for (int c = 0; c < ALPHA; ++c) freq[c] = 0;
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (isLetter(text[i])) ++freq[toLower(text[i]) - 'a'];
        }
    }

    // 编码：过滤非字母并转小写，得到位串；遇未收录字母返回 false
    bool encode(const std::string& rawText, Bitmap& bits, std::string& filtered, std::string& err) const {
        bits.clear();
        filtered.clear();
        if (leaves_ == 0) {
            err = "尚未建树，无法编码";
            return false;
        }
        for (std::size_t i = 0; i < rawText.size(); ++i) {
            char c = rawText[i];
            if (!isLetter(c)) continue;
            c = toLower(c);
            int k = c - 'a';
            if (!table_[k].present) {
                err = std::string("字母 '") + c + "' 不在码表中（原文第 " + std::to_string(i + 1) + " 个字符），无法编码";
                return false;
            }
            filtered.push_back(c);
            const std::string& code = table_[k].code;
            for (std::size_t b = 0; b < code.size(); ++b) bits.pushBit(code[b] == '1');
        }
        return true;
    }

    // 解码：同一棵树逐位下行，到叶输出字母并回根
    bool decode(const Bitmap& bits, std::string& out, std::string& err) const {
        out.clear();
        if (leaves_ == 0 || root_ == -1) {
            err = "尚未建树，无法解码";
            return false;
        }
        if (leaves_ == 1) {
            char ch = 0;
            for (int c = 0; c < ALPHA; ++c) if (table_[c].present) ch = static_cast<char>('a' + c);
            for (std::size_t i = 0; i < bits.size(); ++i) {
                if (bits.test(i)) {
                    err = "位串非法：单字母码表只接受位 0（第 " + std::to_string(i + 1) + " 位为 1）";
                    return false;
                }
                out.push_back(ch);
            }
            return true;
        }
        int cur = root_;
        for (std::size_t i = 0; i < bits.size(); ++i) {
            int bit = bits.test(i) ? 1 : 0;
            cur = bit ? tree_.rightChild(cur) : tree_.leftChild(cur);
            if (cur == -1) {
                err = "位串非法：第 " + std::to_string(i + 1) + " 位走到了空分支";
                return false;
            }
            if (tree_.isLeaf(cur)) {
                out.push_back(tree_.value(cur).ch);
                cur = root_;
            }
        }
        if (cur != root_) {
            err = "位串被截断：末尾码字不完整，解码停在内部结点";
            return false;
        }
        return true;
    }

    int totalLetters() const { return total_; }
    int letterCount() const { return leaves_; }
    const Entry& entry(int c) const { return table_[c]; }

    // 有效载荷 = Σ 频数 × 码长
    long long payloadBits() const {
        long long s = 0;
        for (int c = 0; c < ALPHA; ++c) if (table_[c].present) s += static_cast<long long>(table_[c].freq) * static_cast<long long>(table_[c].code.size());
        return s;
    }

    // 码表写入文件
    bool save(const std::string& path, std::string& err) const {
        std::ofstream out(path.c_str());
        if (!out) { err = "无法写入码表文件: " + path; return false; }
        out << "# HUFFMAN CODE TABLE v1\n";
        out << "total_freq " << total_ << "\n";
        out << "letters " << leaves_ << "\n";
        for (int c = 0; c < ALPHA; ++c) {
            if (table_[c].present) out << static_cast<char>('a' + c) << ' ' << table_[c].freq << ' ' << table_[c].code << "\n";
        }
        return static_cast<bool>(out);
    }

    // 读回码表并按码字重建解码树
    bool load(const std::string& path, std::string& err) {
        std::ifstream in(path.c_str());
        if (!in) { err = "无法打开码表文件: " + path; return false; }
        reset();
        std::string line;
        int declaredLetters = -1;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::istringstream iss(line);
            std::string a;
            if (!(iss >> a)) continue;
            if (a[0] == '#') continue;
            if (a == "total_freq") { iss >> total_; continue; }
            if (a == "letters") { iss >> declaredLetters; continue; }
            if (a.size() != 1 || a[0] < 'a' || a[0] > 'z') { err = "码表格式错误: " + line; return false; }
            int k = a[0] - 'a';
            int f = 0;
            std::string code;
            if (!(iss >> f >> code)) { err = "码表行缺少频数或码字: " + line; return false; }
            if (table_[k].present) { err = "码表重复字母: " + a; return false; }
            table_[k].freq = f;
            table_[k].present = true;
            table_[k].code = code;
            ++leaves_;
        }
        if (leaves_ == 0) { err = "码表为空"; return false; }
        if (declaredLetters >= 0 && declaredLetters != leaves_) { err = "码表字母数与声明不符"; return false; }
        return rebuildTree(err);
    }

private:
    void reset() {
        for (int c = 0; c < ALPHA; ++c) table_[c] = Entry();
        tree_.clear();
        root_ = -1;
        leaves_ = 0;
        total_ = 0;
    }

    void genCodes(int u, const std::string& code) {
        if (tree_.isLeaf(u)) {
            int c = tree_.value(u).ch - 'a';
            if (c >= 0 && c < ALPHA) table_[c].code = code;
            return;
        }
        genCodes(tree_.leftChild(u), code + "0");
        genCodes(tree_.rightChild(u), code + "1");
    }

    bool rebuildTree(std::string& err) {
        if (leaves_ == 1) {
            for (int c = 0; c < ALPHA; ++c) {
                if (!table_[c].present) continue;
                if (table_[c].code != "0") { err = "单字母码表的码字必须为 0"; return false; }
                HNode n;
                n.freq = table_[c].freq;
                n.ch = static_cast<char>('a' + c);
                root_ = tree_.addNode(n);
                tree_.setRoot(root_);
                return true;
            }
        }
        HNode r;
        r.freq = 0;
        r.ch = 0;
        root_ = tree_.addNode(r);
        tree_.setRoot(root_);
        for (int c = 0; c < ALPHA; ++c) {
            if (!table_[c].present) continue;
            const std::string& code = table_[c].code;
            if (code.empty()) { err = "码表存在空码字"; return false; }
            int cur = root_;
            for (std::size_t i = 0; i < code.size(); ++i) {
                if (code[i] != '0' && code[i] != '1') { err = "码字含非 0/1 字符"; return false; }
                // ch != 0 表示该结点已是某个字母的叶子；继续下行说明前缀冲突
                if (tree_.value(cur).ch != 0) { err = "码表不是前缀码（某码字是另一码字的前缀）"; return false; }
                int next = (code[i] == '0') ? tree_.leftChild(cur) : tree_.rightChild(cur);
                if (next == -1) {
                    HNode nd;
                    nd.freq = 0;
                    nd.ch = 0;
                    next = tree_.addNode(nd);
                    if (code[i] == '0') tree_.setLeft(cur, next);
                    else tree_.setRight(cur, next);
                }
                cur = next;
            }
            // 码字终点必须是未被占用的叶子
            if (tree_.value(cur).ch != 0) { err = "码表存在重复码字"; return false; }
            if (tree_.leftChild(cur) != -1 || tree_.rightChild(cur) != -1) {
                err = "码表不是前缀码（某码字是另一码字的前缀）";
                return false;
            }
            tree_.value(cur).ch = static_cast<char>('a' + c);
            tree_.value(cur).freq = table_[c].freq;
        }
        return true;
    }

    BinTree<HNode> tree_;
    Entry table_[ALPHA];
    int root_;
    int leaves_;
    int total_;
};

std::string stripCR(const std::string& s) {
    if (!s.empty() && s.back() == '\r') return s.substr(0, s.size() - 1);
    return s;
}

bool readAll(const std::string& path, std::string& out) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) return false;
    std::ostringstream oss;
    oss << in.rdbuf();
    out = oss.str();
    return true;
}

bool readFirstLine(const std::string& path, std::string& out) {
    std::ifstream in(path.c_str());
    if (!in) return false;
    if (!std::getline(in, out)) out.clear();
    out = stripCR(out);
    return true;
}

std::string bitsPreview(const Bitmap& bits, std::size_t limit) {
    std::string s = bits.toString();
    if (s.size() <= limit) return s;
    return s.substr(0, limit) + "...(共 " + std::to_string(s.size()) + " 位，此处截断显示)";
}

// 打印一次完整的 "频数/码表/位串/有效位数/解码" 结果
void printResult(const Huffman& h, const Bitmap& bits, const std::string& decoded, bool showAll) {
    std::cout << "  码表（字母 频数 码字）：\n";
    for (int c = 0; c < ALPHA; ++c) {
        if (!h.entry(c).present) continue;
        std::cout << "  " << static_cast<char>('a' + c) << " " << h.entry(c).freq << " " << h.entry(c).code << "\n";
    }
    std::cout << "  bits " << bitsPreview(bits, showAll ? bits.size() : 120) << "\n";
    std::cout << "  valid_bits " << bits.size() << "\n";
    std::cout << "  decoded " << decoded << "\n";
}

void runDemo() {
    std::cout << "========== 实验二 Huffman 文本编解码：内置演示 ==========\n";
    std::cout << "流程：统计 A–Z（转小写）→ 最小堆合并建树（左 0 右 1）→ 生成码表 → 位图编码 → 同树解码回验。\n";
    std::cout << "优先队列比较规则：先比频数（小者优先），频数相同比生成序号（先建者优先）；并列选择不唯一会导致码字不同，但均为合法 Huffman 树。\n\n";

    // [1] aaabbc
    std::cout << "[1] 语料 aaabbc，编码文本 aaabbc\n";
    {
        Huffman h;
        int freq[ALPHA];
        Huffman::countLetters("aaabbc", freq);
        std::string err;
        h.build(freq, err);
        Bitmap bits;
        std::string filtered, dec;
        h.encode("aaabbc", bits, filtered, err);
        h.decode(bits, dec, err);
        std::cout << "  频数：";
        for (int c = 0; c < ALPHA; ++c) if (h.entry(c).present) std::cout << static_cast<char>('a' + c) << "=" << h.entry(c).freq << " ";
        std::cout << "\n";
        printResult(h, bits, dec, true);
        std::cout << "  verify " << (dec == filtered ? "OK（解码与过滤后原文一致）" : "MISMATCH") << "\n\n";
    }

    // [2] aaaa 单字母
    std::cout << "[2] 单字母语料 aaaa，编码 aa（约定字母编码为 0）\n";
    {
        Huffman h;
        int freq[ALPHA];
        Huffman::countLetters("aaaa", freq);
        std::string err;
        h.build(freq, err);
        Bitmap bits;
        std::string filtered, dec;
        h.encode("aa", bits, filtered, err);
        h.decode(bits, dec, err);
        printResult(h, bits, dec, true);
        std::cout << "  verify " << (dec == filtered ? "OK" : "MISMATCH") << "\n\n";
    }

    // [3] 空语料
    std::cout << "[3] 空语料（无任何字母）\n";
    {
        Huffman h;
        int freq[ALPHA];
        Huffman::countLetters("12345 ... !!!", freq);
        std::string err;
        bool ok = h.build(freq, err);
        std::cout << "  " << (ok ? "咦，不应建树成功" : ("错误：" + err)) << "\n\n";
    }

    // [4] 码表未收录字母
    std::cout << "[4] 语料 abc 建树，编码文本 abz（z 未收录）\n";
    {
        Huffman h;
        int freq[ALPHA];
        Huffman::countLetters("abc", freq);
        std::string err;
        h.build(freq, err);
        Bitmap bits;
        std::string filtered;
        bool ok = h.encode("abz", bits, filtered, err);
        std::cout << "  " << (ok ? "咦，不应编码成功" : ("错误：" + err)) << "\n\n";
    }

    // [5] Avalon 26 字母参考频数
    std::cout << "[5] 《I Have a Dream》Avalon 版 26 项参考频数（avalon_frequencies.txt）\n";
    {
        std::string content;
        if (!readAll("exp/exp2/data/avalon_frequencies.txt", content)) {
            std::cout << "  找不到 exp/exp2/data/avalon_frequencies.txt（请在仓库根目录运行）\n\n";
        } else {
            int freq[ALPHA];
            for (int c = 0; c < ALPHA; ++c) freq[c] = 0;
            std::istringstream iss(content);
            std::string letter;
            int f;
            while (iss >> letter >> f) {
                if (letter.size() == 1 && letter[0] >= 'a' && letter[0] <= 'z') freq[letter[0] - 'a'] = f;
            }
            Huffman h;
            std::string err;
            h.build(freq, err);
            int sum = 0;
            for (int c = 0; c < ALPHA; ++c) sum += freq[c];
            std::cout << "  字母总数 = " << sum << "（参考 6,801）  " << (sum == 6801 ? "[OK]" : "[不符]") << "\n";
            std::cout << "  有效载荷 = " << h.payloadBits() << " 位（参考 28,550）  " << (h.payloadBits() == 28550 ? "[OK]" : "[不符]") << "\n";
            Bitmap bits;
            std::string filtered, dec;
            if (h.encode("Dream!", bits, filtered, err)) {
                h.decode(bits, dec, err);
                printResult(h, bits, dec, true);
                std::cout << "  verify " << (dec == filtered && dec == "dream" ? "OK（\"Dream!\" → dream）" : "MISMATCH") << "\n";
            } else {
                std::cout << "  错误：" << err << "\n";
            }
            std::cout << "\n";
        }
    }

    // [6] training_letters.txt 正文统计
    std::cout << "[6] training_letters.txt 正文统计与完整编解码\n";
    {
        std::string text;
        if (!readAll("exp/exp2/data/training_letters.txt", text)) {
            std::cout << "  找不到 exp/exp2/data/training_letters.txt（请在仓库根目录运行）\n\n";
        } else {
            int freq[ALPHA];
            Huffman::countLetters(text, freq);
            Huffman h;
            std::string err;
            h.build(freq, err);
            std::cout << "  正文共 " << h.totalLetters() << " 个字母（A–Z），不同字母 " << h.letterCount() << " 个\n";
            std::string firstLine = text.substr(0, text.find('\n'));
            Bitmap bits;
            std::string filtered, dec;
            h.encode(firstLine, bits, filtered, err);
            h.decode(bits, dec, err);
            std::cout << "  编码首行：\"" << firstLine << "\"\n";
            printResult(h, bits, dec, false);
            std::cout << "  verify " << (dec == filtered ? "OK" : "MISMATCH") << "\n";
            // 整篇编码再回验
            Bitmap all;
            std::string allFiltered, allDec;
            h.encode(text, all, allFiltered, err);
            h.decode(all, allDec, err);
            std::cout << "  整篇编码：有效载荷 " << all.size() << " 位，" << (allDec == allFiltered ? "整篇解码回验 OK" : "整篇回验 MISMATCH") << "\n\n";
        }
    }
    std::cout << "结论：建树 O(k log k)（k 为不同字母数，≤26）；编码 O(n·平均码长)；解码 O(有效位数)。\n";
    std::cout << "有效载荷 = 正文编码位数；附加信息 = 码表（每个字母的频数与码字）或树结构 + 有效位数，解码端必须知道才能还原。\n";
}

int runFiles(const std::string& corpusPath, const std::string& textPath) {
    std::string corpus, text;
    if (!readAll(corpusPath, corpus)) { std::cerr << "无法读取语料文件: " << corpusPath << "\n"; return 1; }
    if (!readFirstLine(textPath, text)) { std::cerr << "无法读取待编码文本: " << textPath << "\n"; return 1; }
    int freq[ALPHA];
    Huffman::countLetters(corpus, freq);
    Huffman h;
    std::string err;
    if (!h.build(freq, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    std::cout << "语料: " << corpusPath << "（" << h.totalLetters() << " 个字母，不同字母 " << h.letterCount() << " 个）\n";
    std::cout << "待编码文本: \"" << text << "\"\n";
    Bitmap bits;
    std::string filtered, dec;
    if (!h.encode(text, bits, filtered, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    if (!h.decode(bits, dec, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    printResult(h, bits, dec, true);
    std::cout << "verify " << (dec == filtered ? "OK（解码与过滤后原文一致）" : "MISMATCH") << "\n";
    return 0;
}

int runFreq(const std::string& freqPath, const std::string& text) {
    std::string content;
    if (!readAll(freqPath, content)) { std::cerr << "无法读取频数文件: " << freqPath << "\n"; return 1; }
    int freq[ALPHA];
    for (int c = 0; c < ALPHA; ++c) freq[c] = 0;
    std::istringstream iss(content);
    std::string letter;
    int f;
    int lines = 0;
    while (iss >> letter >> f) {
        if (letter.size() == 1 && letter[0] >= 'a' && letter[0] <= 'z') { freq[letter[0] - 'a'] = f; ++lines; }
        else if (letter.size() == 1 && letter[0] >= 'A' && letter[0] <= 'Z') { freq[letter[0] - 'A'] = f; ++lines; }
    }
    if (lines == 0) { std::cout << "错误：频数文件没有有效行\n"; return 1; }
    Huffman h;
    std::string err;
    if (!h.build(freq, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    int sum = 0;
    for (int c = 0; c < ALPHA; ++c) sum += freq[c];
    std::cout << "频数文件: " << freqPath << "（" << lines << " 行，字母总数 " << sum << "，有效载荷 " << h.payloadBits() << " 位）\n";
    std::cout << "待编码文本: \"" << text << "\"\n";
    Bitmap bits;
    std::string filtered, dec;
    if (!h.encode(text, bits, filtered, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    if (!h.decode(bits, dec, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    printResult(h, bits, dec, true);
    std::cout << "verify " << (dec == filtered ? "OK" : "MISMATCH") << "\n";
    return 0;
}

int runSave(const std::string& corpusPath, const std::string& codePath) {
    std::string corpus;
    if (!readAll(corpusPath, corpus)) { std::cerr << "无法读取语料文件: " << corpusPath << "\n"; return 1; }
    int freq[ALPHA];
    Huffman::countLetters(corpus, freq);
    Huffman h;
    std::string err;
    if (!h.build(freq, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    if (!h.save(codePath, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    std::cout << "已写入码表: " << codePath << "（" << h.letterCount() << " 个字母，总数 " << h.totalLetters() << "）\n";
    return 0;
}

int runLoad(const std::string& codePath, const std::string& text) {
    Huffman h;
    std::string err;
    if (!h.load(codePath, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    Bitmap bits;
    std::string filtered, dec;
    if (!h.encode(text, bits, filtered, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    if (!h.decode(bits, dec, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    printResult(h, bits, dec, true);
    std::cout << "verify " << (dec == filtered ? "OK" : "MISMATCH") << "\n";
    return 0;
}

int runDecode(const std::string& codePath, const std::string& bitsPath) {
    Huffman h;
    std::string err;
    if (!h.load(codePath, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    std::string bitsText;
    if (!readAll(bitsPath, bitsText)) { std::cerr << "无法读取位串文件: " << bitsPath << "\n"; return 1; }
    Bitmap bits;
    std::size_t validBits = 0;
    bool hasValidLine = false;
    // 文件格式：若干行 0/1 位串；可另含一行 "valid_bits N" 指定有效位数
    std::istringstream iss(bitsText);
    std::string line;
    std::size_t total = 0;
    std::string all;
    while (std::getline(iss, line)) {
        line = stripCR(line);
        std::istringstream ls(line);
        std::string first;
        if (!(ls >> first)) continue;
        if (first == "valid_bits") { ls >> validBits; hasValidLine = true; continue; }
        if (first == "bits") { std::string b; ls >> b; line = b; }
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == ' ' || line[i] == '\t') continue;
            if (line[i] != '0' && line[i] != '1') {
                std::cout << "错误：位串含非法字符 '" << line[i] << "'（第 " << total + 1 << " 位），无法解码\n";
                return 1;
            }
            all.push_back(line[i]);
            ++total;
        }
    }
    if (total == 0) { std::cout << "错误：位串为空\n"; return 1; }
    if (!hasValidLine) validBits = total;
    if (validBits > total) { std::cout << "错误：valid_bits " << validBits << " 超过位串长度 " << total << "\n"; return 1; }
    for (std::size_t i = 0; i < validBits; ++i) bits.pushBit(all[i] == '1');
    std::string dec;
    if (!h.decode(bits, dec, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    std::cout << "valid_bits " << validBits << "\n";
    std::cout << "decoded " << dec << "\n";
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    initConsole();
    if (argc == 1) { runDemo(); return 0; }
    std::string a1 = argv[1];
    if (a1 == "-h" || a1 == "--help") {
        std::cout << "用法:\n"
                  << "  exp2                             内置演示\n"
                  << "  exp2 <语料.txt> <文本.txt>        建树、编码文本第一行并回验\n"
                  << "  exp2 --freq <freq.txt> \"文本\"     用 26 行频数建树\n"
                  << "  exp2 --save <语料.txt> <码表.txt>  写码表（选做）\n"
                  << "  exp2 --load <码表.txt> \"文本\"     读码表编解码（选做）\n"
                  << "  exp2 --decode <码表.txt> <位串.txt> 读码表解码位串文件（选做）\n";
        return 0;
    }
    if (a1 == "--freq") {
        if (argc < 4) { std::cerr << "用法: exp2 --freq <freq.txt> \"文本\"\n"; return 1; }
        return runFreq(argv[2], argv[3]);
    }
    if (a1 == "--save") {
        if (argc < 4) { std::cerr << "用法: exp2 --save <语料.txt> <码表.txt>\n"; return 1; }
        return runSave(argv[2], argv[3]);
    }
    if (a1 == "--load") {
        if (argc < 4) { std::cerr << "用法: exp2 --load <码表.txt> \"文本\"\n"; return 1; }
        return runLoad(argv[2], argv[3]);
    }
    if (a1 == "--decode") {
        if (argc < 4) { std::cerr << "用法: exp2 --decode <码表.txt> <位串.txt>\n"; return 1; }
        return runDecode(argv[2], argv[3]);
    }
    if (argc >= 3) return runFiles(argv[1], argv[2]);
    std::cerr << "参数不足，用 exp2 --help 查看用法\n";
    return 1;
}
