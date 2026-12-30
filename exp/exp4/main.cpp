// exp4 百万条计量检测记录排序 —— 自编向量 + 希尔/快速/归并/堆/直接插入排序 + 统计量 + 基准 + 外部排序
// 用法：
//   exp4                                    8 条记录演示（希尔排序逐趟输出 + 统计量）
//   exp4 sort <in.txt> <out.txt>            按绝对误差升序导出完整清单并输出统计量
//   exp4 stats <in.txt>                     只输出统计量
//   exp4 bench <benchmark 目录> [--csv 文件] 九个必做基准 + 1 万条直接插入对照
//   exp4 external <in.txt> <out.txt> [每段条数]  外部排序（选做，默认每段 100000 条）
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <filesystem>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

#include "mystl/my_vector.h"
#include "mystl/my_sort.h"
#include "mystl/my_heap.h"

using mystl::vector;

namespace {

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
}

struct Record {
    int id;
    int station;
    int err;
};

inline int absErr(const Record& r) { return r.err < 0 ? -r.err : r.err; }

// ---------------- 统计工具类型 ----------------
struct Counter {
    long long cmp;
    long long move;
    Counter() : cmp(0), move(0) {}
};

// 包装类型：拷贝/移动构造与赋值都计入"搬移次数"（与算法无关的统一口径）
struct Counted {
    Record r;
    static Counter* ctr;
    Counted() : r() { r.id = 0; r.station = 0; r.err = 0; }
    explicit Counted(const Record& rec) : r(rec) {}
    Counted(const Counted& o) : r(o.r) { if (ctr) ++ctr->move; }
    Counted(Counted&& o) noexcept : r(o.r) { if (ctr) ++ctr->move; }
    Counted& operator=(const Counted& o) { r = o.r; if (ctr) ++ctr->move; return *this; }
    Counted& operator=(Counted&& o) noexcept { r = o.r; if (ctr) ++ctr->move; return *this; }
};
Counter* Counted::ctr = nullptr;

struct AbsCmp {
    bool operator()(const Record& a, const Record& b) const { return absErr(a) < absErr(b); }
};
struct CountCmp {
    Counter* ctr;
    explicit CountCmp(Counter* c) : ctr(c) {}
    bool operator()(const Counted& a, const Counted& b) const { ++ctr->cmp; return absErr(a.r) < absErr(b.r); }
};

enum Algo { ALG_SHELL = 0, ALG_QUICK, ALG_MERGE, ALG_HEAP, ALG_INSERTION };
const char* algoName(int a) {
    switch (a) {
        case ALG_SHELL: return "shell";
        case ALG_QUICK: return "quick";
        case ALG_MERGE: return "merge";
        case ALG_HEAP: return "heap";
        case ALG_INSERTION: return "insertion";
    }
    return "?";
}
const char* algoNameCN(int a) {
    switch (a) {
        case ALG_SHELL: return "希尔排序";
        case ALG_QUICK: return "快速排序";
        case ALG_MERGE: return "归并排序";
        case ALG_HEAP: return "堆排序";
        case ALG_INSERTION: return "直接插入";
    }
    return "?";
}

void sortRecords(vector<Record>& v, int algo) {
    AbsCmp cmp;
    switch (algo) {
        case ALG_SHELL: mystl::shell_sort(v.begin(), v.end(), cmp); break;
        case ALG_QUICK: mystl::quick_sort(v.begin(), v.end(), cmp); break;
        case ALG_MERGE: mystl::merge_sort(v.begin(), v.end(), cmp); break;
        case ALG_HEAP: mystl::heap_sort(v.begin(), v.end(), cmp); break;
        case ALG_INSERTION: mystl::insertion_sort(v.begin(), v.end(), cmp); break;
    }
}

void sortCounted(vector<Counted>& v, int algo, CountCmp& cmp) {
    switch (algo) {
        case ALG_SHELL: mystl::shell_sort(v.begin(), v.end(), cmp); break;
        case ALG_QUICK: mystl::quick_sort(v.begin(), v.end(), cmp); break;
        case ALG_MERGE: mystl::merge_sort(v.begin(), v.end(), cmp); break;
        case ALG_HEAP: mystl::heap_sort(v.begin(), v.end(), cmp); break;
        case ALG_INSERTION: mystl::insertion_sort(v.begin(), v.end(), cmp); break;
    }
}

// ---------------- 快速输入（fread 缓冲） ----------------
class FastScanner {
public:
    explicit FastScanner(const std::string& path) : f_(std::fopen(path.c_str(), "rb")), buf_(), pos_(0), len_(0) {
        buf_.resize(1 << 20);
        if (!f_) error_ = "无法打开文件: " + path;
    }
    ~FastScanner() { if (f_) std::fclose(f_); }
    bool good() const { return f_ != nullptr && error_.empty(); }
    const std::string& error() const { return error_; }

    bool nextInt(long long& out) {
        int c;
        do {
            c = nextChar();
            if (c == -1) return false;
        } while (c == ' ' || c == '\n' || c == '\r' || c == '\t');
        bool neg = false;
        if (c == '-' || c == '+') { neg = (c == '-'); c = nextChar(); }
        long long v = 0;
        bool any = false;
        while (c >= '0' && c <= '9') { v = v * 10 + (c - '0'); any = true; c = nextChar(); }
        if (!any) return false;
        out = neg ? -v : v;
        return true;
    }

private:
    int nextChar() {
        if (pos_ >= len_) {
            len_ = std::fread(&buf_[0], 1, buf_.size(), f_);
            pos_ = 0;
            if (len_ == 0) return -1;
        }
        return static_cast<unsigned char>(buf_[pos_++]);
    }
    FILE* f_;
    vector<char> buf_;
    std::size_t pos_, len_;
    std::string error_;
};

// ---------------- 快速文本输出 ----------------
class TextWriter {
public:
    explicit TextWriter(const std::string& path) : f_(std::fopen(path.c_str(), "wb")) {}
    ~TextWriter() { close(); }
    bool good() const { return f_ != nullptr; }
    void close() {
        flush();
        if (f_) { std::fclose(f_); f_ = nullptr; }
    }
    void appendInt(long long v) {
        char tmp[32];
        int n = std::snprintf(tmp, sizeof(tmp), "%lld", v);
        buf_.append(tmp, static_cast<std::size_t>(n));
    }
    void appendRecord(const Record& r) {
        appendInt(r.id); buf_.push_back(' ');
        appendInt(r.station); buf_.push_back(' ');
        appendInt(r.err); buf_.push_back('\n');
        if (buf_.size() >= (1u << 20)) flush();
    }
    void appendLine(const std::string& s) {
        buf_ += s;
        buf_.push_back('\n');
        if (buf_.size() >= (1u << 20)) flush();
    }
    void flush() {
        if (f_ && !buf_.empty()) {
            std::fwrite(buf_.data(), 1, buf_.size(), f_);
            buf_.clear();
        }
    }

private:
    FILE* f_;
    std::string buf_;
};

bool readRecords(const std::string& path, vector<Record>& out, std::string& err, long long* countOut = nullptr) {
    FastScanner sc(path);
    if (!sc.good()) { err = sc.error(); return false; }
    long long n = 0;
    if (!sc.nextInt(n)) { err = "格式错误：缺少记录数 n"; return false; }
    if (n < 0 || n > 200000000LL) { err = "格式错误：记录数非法"; return false; }
    out.clear();
    out.reserve(static_cast<std::size_t>(n));
    for (long long i = 0; i < n; ++i) {
        long long id = 0, st = 0, e = 0;
        if (!sc.nextInt(id) || !sc.nextInt(st) || !sc.nextInt(e)) {
            err = "格式错误：第 " + std::to_string(i + 1) + " 条记录不完整（声明 n=" + std::to_string(n) + "）";
            return false;
        }
        Record r;
        r.id = static_cast<int>(id);
        r.station = static_cast<int>(st);
        r.err = static_cast<int>(e);
        out.push_back(r);
    }
    if (countOut) *countOut = n;
    return true;
}

// ---------------- 统计量 ----------------
struct Stats {
    long long n;
    long long p50, p95, p99, maxAbs, outCount;
    Stats() : n(0), p50(0), p95(0), p99(0), maxAbs(0), outCount(0) {}
};

// 最近秩法：p 分位数取升序序列第 ceil(p*n) 项（1 起）；超差：|err| > 100
Stats computeStats(const vector<Record>& sorted) {
    Stats s;
    s.n = static_cast<long long>(sorted.size());
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        if (absErr(sorted[i]) > 100) ++s.outCount;
    }
    if (s.n == 0) return s;
    long long k50 = (50 * s.n + 99) / 100;   // ceil(0.50 n)
    long long k95 = (95 * s.n + 99) / 100;   // ceil(0.95 n)
    long long k99 = (99 * s.n + 99) / 100;   // ceil(0.99 n)
    s.p50 = absErr(sorted[static_cast<std::size_t>(k50 - 1)]);
    s.p95 = absErr(sorted[static_cast<std::size_t>(k95 - 1)]);
    s.p99 = absErr(sorted[static_cast<std::size_t>(k99 - 1)]);
    s.maxAbs = absErr(sorted.back());
    return s;
}

std::string statsLine(const Stats& s) {
    std::ostringstream os;
    os << "P50=" << s.p50 << " P95=" << s.p95 << " P99=" << s.p99 << " MAX=" << s.maxAbs << " OUT=" << s.outCount;
    return os.str();
}

double msSince(std::chrono::steady_clock::time_point t0) {
    std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

// ---------------- 演示：8 条记录 ----------------
void printAbsSeq(const vector<Record>& a) {
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (i) std::cout << ' ';
        std::cout << absErr(a[i]);
    }
}

void demoShellVerbose(const vector<Record>& src) {
    vector<Record> a = src;
    std::size_t n = a.size();
    std::cout << "  初始绝对误差序列: ";
    printAbsSeq(a);
    std::cout << "\n";
    if (n < 2) return;
    std::size_t h = 1;
    while (h < n) h = h * 2 + 1;
    h = (h - 1) / 2; // 最大 2^k-1 < n
    while (h >= 1) {
        for (std::size_t i = h; i < n; ++i) {
            Record key = a[i];
            std::size_t j = i;
            while (j >= h && AbsCmp()(key, a[j - h])) { a[j] = a[j - h]; j -= h; }
            a[j] = key;
        }
        std::cout << "  增量 " << h << " 后: ";
        printAbsSeq(a);
        std::cout << "\n";
        if (h == 1) break;
        h = (h - 1) / 2;
    }
}

int runDemo() {
    std::cout << "========== 实验四 百万条计量检测记录排序：8 条记录演示 ==========\n";
    std::string err;
    vector<Record> recs;
    if (!readRecords("exp/exp4/data/readings_demo.txt", recs, err)) {
        std::cout << "读取 exp/exp4/data/readings_demo.txt 失败：" << err << "（请在仓库根目录运行）\n";
        return 1;
    }
    std::cout << "输入（readings_demo.txt，n=" << recs.size() << "）：id station err\n";
    for (std::size_t i = 0; i < recs.size(); ++i) {
        std::cout << "  " << recs[i].id << " " << recs[i].station << " " << recs[i].err
                  << "   |err|=" << absErr(recs[i]) << "\n";
    }
    std::cout << "\n希尔排序（Hibbard 增量 2^k-1）逐趟结果（按绝对误差比较）：\n";
    demoShellVerbose(recs);

    vector<Record> sorted = recs;
    AbsCmp cmp;
    mystl::shell_sort(sorted.begin(), sorted.end(), cmp);
    std::cout << "\n排序后的完整清单（保留编号、工位、带符号误差）：\n";
    std::cout << "  " << sorted.size() << "\n";
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        std::cout << "  " << sorted[i].id << " " << sorted[i].station << " " << sorted[i].err << "\n";
    }
    Stats s = computeStats(sorted);
    std::cout << "\n统计量（最近秩法，超差判定 |err| > 100 μm）：\n  " << statsLine(s) << "\n";
    bool ok = (s.p50 == 4 && s.p95 == 8 && s.p99 == 8 && s.maxAbs == 8 && s.outCount == 0);
    std::cout << "  与参考值（P50=4 P95=8 P99=8 MAX=8 OUT=0）对比: " << (ok ? "[OK]" : "[不符]") << "\n";
    return 0;
}

// ---------------- sort / stats 子命令 ----------------
int runSort(const std::string& inPath, const std::string& outPath) {
    std::string err;
    vector<Record> recs;
    if (!readRecords(inPath, recs, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    vector<Record> out = recs;
    AbsCmp cmp;
    mystl::merge_sort(out.begin(), out.end(), cmp); // 稳定，同 |err| 保持输入相对次序
    if (!mystl::is_sorted(out.begin(), out.end(), cmp)) { std::cout << "错误：排序结果未通过有序性校验\n"; return 1; }
    // 多重集一致性校验（仅核对，不计时）
    vector<long long> a, b;
    a.reserve(recs.size()); b.reserve(out.size());
    for (std::size_t i = 0; i < recs.size(); ++i) a.push_back((static_cast<long long>(recs[i].id) << 32) ^ (static_cast<unsigned int>(recs[i].err)));
    for (std::size_t i = 0; i < out.size(); ++i) b.push_back((static_cast<long long>(out[i].id) << 32) ^ (static_cast<unsigned int>(out[i].err)));
    mystl::Less<long long> lcmp;
    mystl::merge_sort(a.begin(), a.end(), lcmp);
    mystl::merge_sort(b.begin(), b.end(), lcmp);
    bool sameSet = a.size() == b.size();
    for (std::size_t i = 0; sameSet && i < a.size(); ++i) if (a[i] != b[i]) sameSet = false;
    if (!sameSet) { std::cout << "错误：排序前后记录集合不一致\n"; return 1; }
    {
        TextWriter w(outPath);
        if (!w.good()) { std::cout << "错误：无法写入 " << outPath << "\n"; return 1; }
        w.appendInt(static_cast<long long>(out.size()));
        w.appendLine("");
        for (std::size_t i = 0; i < out.size(); ++i) w.appendRecord(out[i]);
        w.close();
    }
    Stats s = computeStats(out);
    std::cout << "已导出排序清单: " << outPath << "（" << out.size() << " 条，按 |err| 升序，merge_sort 稳定）\n";
    std::cout << statsLine(s) << "\n";
    return 0;
}

int runStats(const std::string& inPath) {
    std::string err;
    vector<Record> recs;
    if (!readRecords(inPath, recs, err)) { std::cout << "错误：" << err << "\n"; return 1; }
    AbsCmp cmp;
    mystl::quick_sort(recs.begin(), recs.end(), cmp);
    Stats s = computeStats(recs);
    std::cout << "n=" << s.n << " " << statsLine(s) << "\n";
    return 0;
}

// ---------------- 基准 ----------------
struct BenchRow {
    int algo;
    long long n;
    std::string pattern;
    long long cmp;
    long long moves;
    double medianMs;
    const char* aux;
};

const char* auxSpace(int algo) {
    switch (algo) {
        case ALG_SHELL: return "O(1)";
        case ALG_QUICK: return "O(log n) 栈";
        case ALG_MERGE: return "O(n)";
        case ALG_HEAP: return "O(1)";
        case ALG_INSERTION: return "O(1)";
    }
    return "?";
}

// 参考统计量（来自 exp/exp4/data/expected_summary.txt）
bool checkReferenceStats(long long n, const Stats& s, std::string& expectText) {
    long long p50 = 0, p95 = 0, p99 = 0, mx = 0, out = 0;
    if (n == 8) { p50 = 4; p95 = 8; p99 = 8; mx = 8; out = 0; }
    else if (n == 10000) { p50 = 41; p95 = 115; p99 = 157; mx = 1259; out = 898; }
    else if (n == 100000) { p50 = 40; p95 = 114; p99 = 155; mx = 1321; out = 8773; }
    else if (n == 1000000) { p50 = 41; p95 = 115; p99 = 156; mx = 1332; out = 88122; }
    else if (n == 10000000) { p50 = 41; p95 = 115; p99 = 156; mx = 1358; out = 877498; }
    else { expectText = "(无参考值)"; return true; }
    std::ostringstream os;
    os << "P50=" << p50 << " P95=" << p95 << " P99=" << p99 << " MAX=" << mx << " OUT=" << out;
    expectText = os.str();
    return s.p50 == p50 && s.p95 == p95 && s.p99 == p99 && s.maxAbs == mx && s.outCount == out;
}

int runBench(const std::string& dir, const std::string& csvPath) {
    std::cout << "========== 实验四 基准测试（计时：单次 sort 调用，>=3 次取中位数；比较/搬移：独立计数遍）==========\n";
    std::cout << "口径：比较次数 = 比较器被调用次数；搬移次数 = 记录被拷贝/移动构造或赋值的次数（swap 记为 3 次）；\n";
    std::cout << "      读文件、复制副本、校验、打印均在计时之外；每组 5 次计时取中位数。\n\n";
    const long long sizes[] = {10000, 100000, 1000000};
    const char* patterns[] = {"random", "nearly_sorted", "by_station"};
    const int REP = 5;
    vector<BenchRow> rows;
    std::ostringstream csv;
    csv << "algorithm,n,pattern,comparisons,moves,median_ms,aux_space\n";

    for (int si = 0; si < 3; ++si) {
        long long n = sizes[si];
        for (int pi = 0; pi < 3; ++pi) {
            std::string path = dir + "/" + patterns[pi] + "_" + std::to_string(n) + ".txt";
            std::string err;
            vector<Record> original;
            std::chrono::steady_clock::time_point tLoad = std::chrono::steady_clock::now();
            if (!readRecords(path, original, err)) {
                std::cout << "错误：读取 " << path << " 失败：" << err << "\n";
                return 1;
            }
            double loadMs = msSince(tLoad);
            // 统计量校验（同一多重集在三种排列下应一致）
            {
                vector<Record> probe = original;
                AbsCmp pcmp;
                mystl::quick_sort(probe.begin(), probe.end(), pcmp);
                Stats ps = computeStats(probe);
                std::string expectText;
                bool okRef = checkReferenceStats(n, ps, expectText);
                std::cout << "[校验] n=" << n << " " << patterns[pi] << " 统计量 " << statsLine(ps)
                          << (okRef ? "  与参考值一致 [OK]" : ("  [不符] 期望 " + expectText).c_str())
                          << "；读入耗时 " << loadMs << " ms\n";
            }
            int algos[5];
            int algoCount = 0;
            algos[algoCount++] = ALG_SHELL;
            algos[algoCount++] = ALG_QUICK;
            algos[algoCount++] = ALG_MERGE;
            algos[algoCount++] = ALG_HEAP;
            if (n == 10000) algos[algoCount++] = ALG_INSERTION;
            for (int ai = 0; ai < algoCount; ++ai) {
                int algo = algos[ai];
                double times[8];
                int tn = 0;
                bool sortedOk = true;
                vector<Record> work; // 复用缓冲区，每轮从 original 重新复制
                AbsCmp cmp;
                for (int r = 0; r < REP; ++r) {
                    work = original; // 复制在计时之外
                    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
                    sortRecords(work, algo);
                    double ms = msSince(t0);
                    times[tn++] = ms;
                    if (!mystl::is_sorted(work.begin(), work.end(), cmp)) sortedOk = false;
                }
                // 小数组直接插入排序取中位数（测试工具，不影响计时）
                for (int r = 1; r < tn; ++r) {
                    double key = times[r];
                    int j = r;
                    while (j > 0 && times[j - 1] > key) { times[j] = times[j - 1]; --j; }
                    times[j] = key;
                }
                double median = times[tn / 2];
                // 计数遍（不计时）
                Counter counter;
                vector<Counted> cw;
                cw.reserve(original.size());
                for (std::size_t i = 0; i < original.size(); ++i) cw.push_back(Counted(original[i]));
                Counted::ctr = &counter;
                CountCmp ccmp(&counter);
                sortCounted(cw, algo, ccmp);
                Counted::ctr = nullptr;
                BenchRow row;
                row.algo = algo;
                row.n = n;
                row.pattern = patterns[pi];
                row.cmp = counter.cmp;
                row.moves = counter.move;
                row.medianMs = median;
                row.aux = auxSpace(algo);
                rows.push_back(row);
                (void)sortedOk;
                csv << algoName(algo) << "," << n << "," << patterns[pi] << "," << counter.cmp << "," << counter.move << ","
                    << median << "," << auxSpace(algo) << "\n";
            }
        }
    }

    std::cout << "\n" << "算法         n         排列             比较次数         搬移次数       中位耗时(ms)   辅助空间\n";
    std::cout << "-----------  ---------  ----------------  ----------------  --------------  -------------  --------------\n";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        char line[256];
        std::snprintf(line, sizeof(line), "%-11s  %-9lld  %-16s  %-16lld  %-14lld  %-13.3f  %s\n",
                      algoNameCN(rows[i].algo), rows[i].n, rows[i].pattern.c_str(), rows[i].cmp, rows[i].moves,
                      rows[i].medianMs, rows[i].aux);
        std::cout << line;
    }
    if (!csvPath.empty()) {
        std::ofstream f(csvPath.c_str(), std::ios::binary);
        if (!f) { std::cout << "错误：无法写入 " << csvPath << "\n"; return 1; }
        f << csv.str();
        std::cout << "\nCSV 已写入: " << csvPath << "\n";
    }
    return 0;
}

// ---------------- 外部排序（选做） ----------------
struct ExtEntry {
    Record rec;
    int run;
};
struct ExtCmp {
    bool operator()(const ExtEntry& a, const ExtEntry& b) const {
        int aa = absErr(a.rec), bb = absErr(b.rec);
        if (aa != bb) return aa < bb;
        return a.run < b.run;
    }
};

class RunReader {
public:
    explicit RunReader(const std::string& path) : f_(std::fopen(path.c_str(), "rb")), buf_(), pos_(0), len_(0) {
        buf_.resize(1 << 12); // 4096 条/缓冲，控制多路归并的内存占用
    }
    ~RunReader() { if (f_) std::fclose(f_); }
    bool good() const { return f_ != nullptr; }
    bool next(Record& out) {
        if (pos_ >= len_) {
            len_ = std::fread(&buf_[0], sizeof(Record), buf_.size(), f_);
            pos_ = 0;
            if (len_ == 0) return false;
        }
        out = buf_[pos_++];
        return true;
    }

private:
    FILE* f_;
    vector<Record> buf_;
    std::size_t pos_, len_;
};

std::size_t peakMemoryKB() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) return static_cast<std::size_t>(pmc.PeakWorkingSetSize / 1024);
    return 0;
#else
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) return static_cast<std::size_t>(ru.ru_maxrss);
    return 0;
#endif
}

int runExternal(const std::string& inPath, const std::string& outPath, long long runMax) {
    namespace fs = std::filesystem;
    if (runMax <= 0) runMax = 100000;
    std::cout << "========== 实验四 外部排序（选做）==========\n";
    std::cout << "参数：每段最多 " << runMax << " 条；分段排序用自编 quick_sort，归并用自编 CompleteHeap（每段堆中仅 1 条候选）\n";

    FastScanner sc(inPath);
    if (!sc.good()) { std::cout << "错误：" << sc.error() << "\n"; return 1; }
    long long n = 0;
    if (!sc.nextInt(n) || n < 0) { std::cout << "错误：缺少记录数 n\n"; return 1; }

    std::error_code ec;
    fs::path tmp = fs::temp_directory_path(ec) / ("ds2026_ext_" + std::to_string(static_cast<long long>(std::chrono::steady_clock::now().time_since_epoch().count())));
    fs::create_directories(tmp, ec);
    if (ec) { std::cout << "错误：无法创建临时目录 " << tmp.string() << "\n"; return 1; }

    // 阶段一：分段排序写盘
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    vector<std::string> runFiles;
    vector<Record> chunk;
    chunk.reserve(static_cast<std::size_t>(runMax));
    long long remaining = n;
    bool readOk = true;
    AbsCmp cmp;
    long long tempBytes = 0;
    while (remaining > 0) {
        chunk.clear();
        long long take = remaining < runMax ? remaining : runMax;
        for (long long i = 0; i < take; ++i) {
            long long id = 0, st = 0, e = 0;
            if (!sc.nextInt(id) || !sc.nextInt(st) || !sc.nextInt(e)) { readOk = false; break; }
            Record r;
            r.id = static_cast<int>(id);
            r.station = static_cast<int>(st);
            r.err = static_cast<int>(e);
            chunk.push_back(r);
        }
        if (!readOk) break;
        mystl::quick_sort(chunk.begin(), chunk.end(), cmp);
        std::string runPath = (tmp / ("run_" + std::to_string(runFiles.size()) + ".bin")).string();
        std::FILE* f = std::fopen(runPath.c_str(), "wb");
        if (!f) { std::cout << "错误：无法写入临时分段 " << runPath << "\n"; return 1; }
        // 分块写出，减少 I/O 次数
        std::size_t done = 0;
        while (done < chunk.size()) {
            std::size_t cnt = (chunk.size() - done > 65536) ? 65536 : (chunk.size() - done);
            std::fwrite(&chunk[done], sizeof(Record), cnt, f);
            done += cnt;
        }
        std::fclose(f);
        tempBytes += static_cast<long long>(chunk.size()) * static_cast<long long>(sizeof(Record));
        runFiles.push_back(runPath);
        remaining -= take;
    }
    if (!readOk) { std::cout << "错误：输入记录不足（剩余 " << remaining << " 条未读）\n"; fs::remove_all(tmp, ec); return 1; }
    double phase1Ms = msSince(t0);
    std::cout << "阶段一（分段 + 段内排序 + 写盘）：" << runFiles.size() << " 段，耗时 " << phase1Ms << " ms，临时分段空间 " << tempBytes << " 字节\n";

    // 阶段二：k 路归并
    std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
    vector<RunReader*> readers;
    readers.reserve(runFiles.size());
    for (std::size_t i = 0; i < runFiles.size(); ++i) readers.push_back(new RunReader(runFiles[i]));
    mystl::CompleteHeap<ExtEntry, ExtCmp> pq;
    for (int i = 0; i < static_cast<int>(readers.size()); ++i) {
        Record r;
        if (readers[i]->next(r)) {
            ExtEntry en;
            en.rec = r;
            en.run = i;
            pq.push(en);
        }
    }
    TextWriter writer(outPath);
    if (!writer.good()) { std::cout << "错误：无法写入 " << outPath << "\n"; return 1; }
    writer.appendInt(n);
    writer.appendLine("");
    long long written = 0;
    long long k50 = (50 * n + 99) / 100, k95 = (95 * n + 99) / 100, k99 = (99 * n + 99) / 100;
    long long p50 = 0, p95 = 0, p99 = 0, maxAbs = 0, outCount = 0;
    int prevAbs = -1;
    bool orderOk = true;
    while (!pq.empty()) {
        ExtEntry en = pq.top();
        pq.pop();
        int a = absErr(en.rec);
        if (a < prevAbs) orderOk = false;
        prevAbs = a;
        writer.appendRecord(en.rec);
        ++written;
        if (written == k50) p50 = a;
        if (written == k95) p95 = a;
        if (written == k99) p99 = a;
        if (written == n) maxAbs = a;
        if (a > 100) ++outCount;
        Record nxt;
        if (readers[en.run]->next(nxt)) {
            en.rec = nxt;
            pq.push(en);
        }
    }
    writer.close();
    double phase2Ms = msSince(t1);
    for (std::size_t i = 0; i < readers.size(); ++i) delete readers[i];
    // 清理临时分段
    for (std::size_t i = 0; i < runFiles.size(); ++i) std::remove(runFiles[i].c_str());
    fs::remove_all(tmp, ec);

    std::cout << "阶段二（" << runFiles.size() << " 路堆归并 + 写出）：耗时 " << phase2Ms << " ms\n";
    std::cout << "输出: " << outPath << "（写入 " << written << " 条，" << (written == n ? "条数与输入一致 [OK]" : "条数与输入不一致 [FAIL]") << "，"
              << (orderOk ? "整体有序 [OK]" : "顺序错误 [FAIL]") << "）\n";
    std::cout << "统计量（归并流式累计）：P50=" << p50 << " P95=" << p95 << " P99=" << p99 << " MAX=" << maxAbs << " OUT=" << outCount << "\n";
    {
        Stats s;
        s.n = n; s.p50 = p50; s.p95 = p95; s.p99 = p99; s.maxAbs = maxAbs; s.outCount = outCount;
        std::string expectText;
        bool okRef = checkReferenceStats(n, s, expectText);
        std::cout << "参考值对比: " << expectText << "  " << (okRef ? "[OK]" : "[不符]") << "\n";
    }
    std::cout << "总耗时 " << (phase1Ms + phase2Ms) << " ms；进程峰值内存（PeakWorkingSet / ru_maxrss）约 " << peakMemoryKB() << " KB；临时分段空间 "
              << tempBytes << " 字节（" << (tempBytes / (1024 * 1024)) << " MiB）\n";
    std::cout << "对照：分段数 = ceil(n / 每段上限) = " << runFiles.size() << "；归并阶段堆中只保留每段 1 条候选，内存与段数、记录大小同阶，不随 n 线性增长。\n";
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    initConsole();
    if (argc == 1) return runDemo();
    std::string cmd = argv[1];
    if (cmd == "-h" || cmd == "--help") {
        std::cout << "用法:\n"
                  << "  exp4                                   8 条记录演示（希尔逐趟 + 统计量）\n"
                  << "  exp4 sort <in.txt> <out.txt>           导出按 |err| 升序的完整清单并输出统计量\n"
                  << "  exp4 stats <in.txt>                    只输出统计量\n"
                  << "  exp4 bench <benchmark目录> [--csv 文件] 基准测试\n"
                  << "  exp4 external <in.txt> <out.txt> [每段条数]  外部排序（选做）\n";
        return 0;
    }
    if (cmd == "sort") {
        if (argc < 4) { std::cerr << "用法: exp4 sort <in.txt> <out.txt>\n"; return 1; }
        return runSort(argv[2], argv[3]);
    }
    if (cmd == "stats") {
        if (argc < 3) { std::cerr << "用法: exp4 stats <in.txt>\n"; return 1; }
        return runStats(argv[2]);
    }
    if (cmd == "bench") {
        std::string dir = (argc >= 3) ? argv[2] : "exp/exp4/data/benchmark";
        std::string csv;
        if (argc >= 5 && std::string(argv[3]) == "--csv") csv = argv[4];
        return runBench(dir, csv);
    }
    if (cmd == "external") {
        if (argc < 4) { std::cerr << "用法: exp4 external <in.txt> <out.txt> [每段条数]\n"; return 1; }
        long long runMax = 100000;
        if (argc >= 5) runMax = std::atoll(argv[4]);
        return runExternal(argv[2], argv[3], runMax);
    }
    std::cerr << "未知命令: " << cmd << "（exp4 --help 查看用法）\n";
    return 1;
}
