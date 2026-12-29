// exp1 表达式计算器 —— 两个自编栈（值栈 + 运算符栈）实现中缀表达式求值
// 用法：
//   exp1                       内置演示（含栈变化过程）
//   exp1 <expressions.txt>     逐行求值，每行输出一个数值或一条错误提示
//   exp1 -i                    交互模式（出错后继续读下一条）
//   exp1 --trace "表达式"      对单条表达式打印栈变化
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <cmath>
#include <iostream>
#include <fstream>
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

#include "mystl/my_stack.h"
#include "mystl/my_vector.h"

using mystl::Stack;
using mystl::vector;

namespace {

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(65001); // 控制台按 UTF-8 输出中文
#endif
}

std::string fmt(double v) {
    if (v == 0.0) v = 0.0; // 消除 -0
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.10g", v);
    return std::string(buf);
}

std::size_t dispWidth(const std::string& s) {
    std::size_t w = 0;
    for (std::size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) { ++w; ++i; }
        else if ((c >> 5) == 0x6) { w += 2; i += 2; }
        else if ((c >> 4) == 0xE) { w += 2; i += 3; }
        else if ((c >> 3) == 0x1E) { w += 2; i += 4; }
        else { ++i; }
    }
    return w;
}

std::string padRight(const std::string& s, std::size_t width) {
    std::size_t w = dispWidth(s);
    if (w >= width) return s + " ";
    return s + std::string(width - w, ' ');
}

std::string repeat(const std::string& s, std::size_t times) {
    std::string out;
    for (std::size_t i = 0; i < times; ++i) out += s;
    return out;
}

double precedence(char op) {
    if (op == '~') return 3.0;              // 一元负号
    if (op == '*' || op == '/') return 2.0; // 乘除
    return 1.0;                             // 加减
}

struct TraceStep {
    std::string token;
    std::string action;
    std::string valueStack;
    std::string opStack;
};

struct EvalResult {
    bool ok;
    double value;
    std::string message; // 出错时为错误原因
    EvalResult() : ok(false), value(0.0) {}
};

std::string snapshotValues(const Stack<double>& vals) {
    std::string s;
    for (std::size_t k = 0; k < vals.size(); ++k) {
        if (k) s += " ";
        s += fmt(vals.at(k));
    }
    if (s.empty()) s = "(空)";
    return s;
}

std::string snapshotOps(const Stack<char>& ops) {
    std::string s;
    for (std::size_t k = 0; k < ops.size(); ++k) {
        if (k) s += " ";
        char c = ops.at(k);
        s += (c == '~') ? std::string("负号") : std::string(1, c);
    }
    if (s.empty()) s = "(空)";
    return s;
}

class Evaluator {
public:
    // 求值一条中缀表达式；trace 非空时记录每一步的栈状态
    EvalResult eval(const std::string& line, vector<TraceStep>* trace = nullptr) {
        Stack<double> vals;
        Stack<char> ops;
        const std::size_t n = line.size();
        std::size_t i = 0;
        bool expectOperand = true; // 当前是否"期望读到操作数"
        bool anyToken = false;

        auto record = [&](const std::string& tok, const std::string& act) {
            if (!trace) return;
            TraceStep s;
            s.token = tok;
            s.action = act;
            s.valueStack = snapshotValues(vals);
            s.opStack = snapshotOps(ops);
            trace->push_back(s);
        };
        auto fail = [&](const std::string& msg) {
            EvalResult r;
            r.ok = false;
            r.message = msg;
            return r;
        };
        // 归约一次栈顶运算符；返回 0 成功、1 缺操作数、2 除零
        auto reduceOne = [&]() -> int {
            char op = ops.top();
            ops.pop();
            if (op == '~') {
                if (vals.size() < 1) return 1;
                double a = vals.top();
                vals.pop();
                vals.push(-a);
                record("(归约)", "一元负号: -(" + fmt(a) + ") = " + fmt(-a));
                return 0;
            }
            if (vals.size() < 2) return 1;
            double b = vals.top();
            vals.pop();
            double a = vals.top();
            vals.pop();
            double r = 0.0;
            switch (op) {
                case '+': r = a + b; break;
                case '-': r = a - b; break;
                case '*': r = a * b; break;
                case '/':
                    if (b == 0.0) return 2;
                    r = a / b;
                    break;
                default: return 1;
            }
            vals.push(r);
            record("(归约)", std::string("归约 ") + fmt(a) + " " + op + " " + fmt(b) + " = " + fmt(r));
            return 0;
        };

        while (i < n) {
            char c = line[i];
            if (c == ' ' || c == '\t' || c == '\r') { ++i; continue; }

            if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') {
                if (!expectOperand) {
                    return fail("缺运算符（第 " + std::to_string(i + 1) + " 列：数字前缺少运算符）");
                }
                std::size_t start = i;
                bool seenDot = false, seenDigit = false;
                double v = 0.0, frac = 0.1;
                while (i < n && (std::isdigit(static_cast<unsigned char>(line[i])) || line[i] == '.')) {
                    if (line[i] == '.') {
                        if (seenDot) {
                            return fail("数字格式错误（第 " + std::to_string(i + 1) + " 列：出现多个小数点）");
                        }
                        seenDot = true;
                    } else {
                        seenDigit = true;
                        if (!seenDot) {
                            v = v * 10.0 + (line[i] - '0');
                        } else {
                            v += (line[i] - '0') * frac;
                            frac *= 0.1;
                        }
                    }
                    ++i;
                }
                if (!seenDigit) {
                    return fail("数字格式错误（第 " + std::to_string(start + 1) + " 列：小数点前后都没有数字）");
                }
                if (i < n && line[i] == '.') {
                    return fail("数字格式错误（第 " + std::to_string(i + 1) + " 列：出现多个小数点）");
                }
                vals.push(v);
                expectOperand = false;
                anyToken = true;
                record(fmt(v), "读入数字 → 压入值栈");
                continue;
            }

            if (c == '(') {
                if (!expectOperand) {
                    return fail("缺运算符（第 " + std::to_string(i + 1) + " 列：'(' 前缺少运算符）");
                }
                ops.push('(');
                expectOperand = true;
                anyToken = true;
                ++i;
                record("(", "左括号 → 压入运算符栈");
                continue;
            }

            if (c == ')') {
                if (expectOperand) {
                    return fail("缺操作数（第 " + std::to_string(i + 1) + " 列：')' 前缺少操作数）");
                }
                bool found = false;
                while (!ops.empty()) {
                    if (ops.top() == '(') { found = true; break; }
                    int rc = reduceOne();
                    if (rc == 1) return fail("缺操作数（第 " + std::to_string(i + 1) + " 列）");
                    if (rc == 2) return fail("除零错误（除数为 0）");
                }
                if (!found) {
                    return fail("括号不匹配：多余的右括号（第 " + std::to_string(i + 1) + " 列）");
                }
                ops.pop(); // 弹出 '('
                expectOperand = false;
                anyToken = true;
                ++i;
                record(")", "右括号 → 归约至 '(' 并弹出左括号");
                continue;
            }

            if (c == '+' || c == '-' || c == '*' || c == '/') {
                if (expectOperand) {
                    if (c == '+') { // 一元正号：无实际运算，忽略
                        ++i;
                        record("+", "一元正号 → 忽略");
                        continue;
                    }
                    if (c == '-') { // 一元负号：优先级最高
                        ops.push('~');
                        anyToken = true;
                        ++i;
                        record("-", "一元负号 → 压入运算符栈");
                        continue;
                    }
                    return fail("缺操作数（第 " + std::to_string(i + 1) + " 列：运算符 '" + std::string(1, c) + "' 前缺少操作数）");
                }
                // 二元运算符：弹出所有"优先级 >= 当前"的栈顶运算符（等号体现左结合）
                while (!ops.empty() && ops.top() != '(' && precedence(ops.top()) >= precedence(c)) {
                    int rc = reduceOne();
                    if (rc == 1) return fail("缺操作数（第 " + std::to_string(i + 1) + " 列）");
                    if (rc == 2) return fail("除零错误（除数为 0）");
                }
                ops.push(c);
                expectOperand = true;
                anyToken = true;
                ++i;
                record(std::string(1, c), "运算符 → 压入运算符栈");
                continue;
            }

            return fail("非法字符 '" + std::string(1, c) + "'（第 " + std::to_string(i + 1) + " 列）");
        }

        if (!anyToken) {
            return fail("空表达式");
        }
        if (expectOperand) {
            return fail("缺操作数（第 " + std::to_string(n + 1) + " 列：表达式在运算符后结束）");
        }
        // 行结束：归约剩余运算符；括号未闭合则报错
        while (!ops.empty()) {
            if (ops.top() == '(') {
                return fail("括号不匹配：缺少右括号（第 " + std::to_string(n + 1) + " 列）");
            }
            int rc = reduceOne();
            if (rc == 1) return fail("缺操作数（第 " + std::to_string(n + 1) + " 列）");
            if (rc == 2) return fail("除零错误（除数为 0）");
        }
        if (vals.size() != 1) {
            return fail("缺运算符（第 " + std::to_string(n + 1) + " 列：表达式结果不唯一）");
        }
        EvalResult r;
        r.ok = true;
        r.value = vals.top();
        return r;
    }
};

std::string stripCR(const std::string& s) {
    if (!s.empty() && s.back() == '\r') return s.substr(0, s.size() - 1);
    return s;
}

void printTrace(const std::string& expr, const vector<TraceStep>& tr) {
    const std::size_t W_STEP = 6, W_TOK = 10, W_ACT = 46, W_VAL = 19, W_OP = 16;
    const std::string bar = "  +" + repeat("-", W_STEP + 2) + "+" + repeat("-", W_TOK + 2) + "+" +
                            repeat("-", W_ACT + 2) + "+" + repeat("-", W_VAL + 2) + "+" + repeat("-", W_OP + 2) + "+\n";
    std::cout << "表达式 \"" << expr << "\" 的求值过程（值栈/运算符栈均按 栈底→栈顶 书写）：\n";
    std::cout << bar;
    std::cout << "  | " << padRight("步骤", W_STEP) << " | " << padRight("读入记号", W_TOK) << " | "
              << padRight("动作", W_ACT) << " | " << padRight("值栈", W_VAL) << " | " << padRight("运算符栈", W_OP) << " |\n";
    std::cout << bar;
    for (std::size_t k = 0; k < tr.size(); ++k) {
        std::cout << "  | " << padRight(std::to_string(k + 1), W_STEP) << " | " << padRight(tr[k].token, W_TOK) << " | "
                  << padRight(tr[k].action, W_ACT) << " | " << padRight(tr[k].valueStack, W_VAL) << " | "
                  << padRight(tr[k].opStack, W_OP) << " |\n";
    }
    std::cout << bar;
}

struct DemoCase {
    const char* input;
    const char* expect; // 正常结果（数值字符串）或 "错:关键词"
    const char* note;
};

void runDemo() {
    std::cout << "========== 实验一 表达式计算器：内置演示 ==========\n";
    std::cout << "规则：括号 > 一元负号 > 乘除 > 加减；同级从左向右结合（栈顶优先级 >= 当前即先归约）。\n\n";
    const DemoCase cases[] = {
        {"2 + 3 * (4 - 1)", "11", "括号与乘加优先级"},
        {"8 / 4 / 2", "1", "除法左结合"},
        {"10.5 + 0.5", "11", "小数及空格"},
        {"1 / (2 - 2)", "错:除零", "计算后的除数为零"},
        {"(1 + 2", "错:括号", "缺少右括号"},
        {"3 +", "错:缺操作数", "运算符后缺操作数"},
        {"2 + a", "错:非法字符", "非法字符"},
        {"2 * -(3 + 4)", "-14", "一元负号（选做）"},
    };
    Evaluator ev;
    std::cout << "  " << padRight("输入", 25) << " " << padRight("结果 / 错误", 41) << " " << "检查内容\n";
    std::cout << "  " << repeat("-", 25) << " " << repeat("-", 41) << " " << repeat("-", 18) << "\n";
    for (std::size_t k = 0; k < sizeof(cases) / sizeof(cases[0]); ++k) {
        EvalResult r = ev.eval(cases[k].input);
        std::string got = r.ok ? fmt(r.value) : ("错误：" + r.message);
        std::string exp = cases[k].expect;
        std::string errPrefix = "错:";
        bool pass;
        if (exp.rfind(errPrefix, 0) == 0) {
            std::string kw = exp.substr(errPrefix.size());
            pass = !r.ok && r.message.find(kw) != std::string::npos;
        } else {
            pass = r.ok && fmt(r.value) == exp;
        }
        std::cout << "  " << padRight(cases[k].input, 25) << " " << padRight(got, 41) << " "
                  << cases[k].note << "  " << (pass ? "[OK]" : "[不符]") << "\n";
    }
    std::cout << "\n";
    vector<TraceStep> tr;
    std::string sample = "2 + 3 * (4 - 1)";
    EvalResult r = ev.eval(sample, &tr);
    std::cout << "演示算例：" << sample << " = " << (r.ok ? fmt(r.value) : r.message) << "\n";
    printTrace(sample, tr);
    std::cout << "\n结论：每个数字/运算符入栈一次、出栈至多一次，时间 O(n)，辅助空间 O(n)（n 为记号数）。\n";
}

int batchFile(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) {
        std::cerr << "无法打开文件: " << path << "\n";
        return 1;
    }
    Evaluator ev;
    vector<TraceStep> dummy; // 不使用
    std::string line;
    while (std::getline(in, line)) {
        line = stripCR(line);
        bool blank = true;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (!std::isspace(static_cast<unsigned char>(line[i]))) { blank = false; break; }
        }
        if (blank) continue;
        EvalResult r = ev.eval(line);
        if (r.ok) std::cout << fmt(r.value) << "\n";
        else std::cout << "错误：" << r.message << "\n";
    }
    return 0;
}

int interactive() {
    Evaluator ev;
    std::cout << "交互模式：每行一条中缀表达式，输入 Ctrl+Z 回车（Windows）或 Ctrl+D（Linux/macOS）结束。\n";
    std::string line;
    while (true) {
        std::cout << "> ";
        std::cout.flush();
        if (!std::getline(std::cin, line)) break;
        line = stripCR(line);
        EvalResult r = ev.eval(line);
        if (r.ok) std::cout << fmt(r.value) << "\n";
        else std::cout << "错误：" << r.message << "\n";
    }
    std::cout << "\n";
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    initConsole();
    if (argc == 1) {
        runDemo();
        return 0;
    }
    std::string arg = argv[1];
    if (arg == "-i" || arg == "--interactive") return interactive();
    if (arg == "--trace") {
        if (argc < 3) {
            std::cerr << "用法: exp1 --trace \"表达式\"\n";
            return 1;
        }
        Evaluator ev;
        vector<TraceStep> tr;
        EvalResult r = ev.eval(argv[2], &tr);
        printTrace(argv[2], tr);
        std::cout << "结果: " << (r.ok ? fmt(r.value) : ("错误：" + r.message)) << "\n";
        return r.ok ? 0 : 0;
    }
    if (arg == "-h" || arg == "--help") {
        std::cout << "用法:\n  exp1                内置演示（含栈变化过程）\n  exp1 <文件>         逐行求值\n  exp1 -i             交互模式\n  exp1 --trace \"表达式\" 打印单条表达式的栈变化\n";
        return 0;
    }
    return batchFile(arg);
}
