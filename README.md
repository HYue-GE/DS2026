# DS2026 —— 算法与数据结构课程实验

四个应用（C++17）共用一套自编数据结构与算法库 `mystl/`；每个实验有独立的 `exp/expN/main.cpp`，无参运行展示内置演示，带参数处理自定义输入。

## 1. 目录结构

```
DS2026/
├── README.md                 本文件
├── README_数据说明.txt        数据包自带说明（未改动）
├── .gitignore                忽略构建产物与大规模本地数据
├── mystl/                    自编库（header-only，全部模板/内联）
│   ├── my_vector.h  my_list.h  my_stack.h  my_queue.h  my_bitmap.h
│   ├── my_bintree.h  my_heap.h  my_leftist_heap.h
│   ├── my_bst.h  my_avl.h  my_splay.h  my_rbtree.h  my_btree.h
│   ├── my_hashtable.h  my_skiplist.h
│   ├── my_graph.h  my_sort.h
│   └── selftest.cpp          自检入口（逐结构断言，全部通过返回 0）
└── exp/
    ├── exp1/  main.cpp  data/expressions.txt
    ├── exp2/  main.cpp  data/{training_letters,tiny_aaabbc,avalon_frequencies}.txt
    ├── exp3/  main.cpp  data/{campus_map,campus_map_unreachable}.txt, campus_routes.png
    └── exp4/  main.cpp  data/{readings_demo,expected_summary}.txt, benchmark/, external/
```

> 数据来自 `DS2026_学生示例数据.zip`，已解压合并进 `exp/`。**所有命令都在仓库根目录 `DS2026/` 下执行**（程序按相对路径 `exp/expN/data/...` 读取示例数据）。
> 大规模基准（`exp/exp4/data/benchmark/`）与外排数据（`exp/exp4/data/external/`）按任务书要求留在本地，不提交 Git；演示小样本随仓库保留。

## 2. 编译器与构建

- 已测工具链：**g++ 16.2.0（MinGW-w64，x86_64，ucrt）**，`-std=c++17 -O2`；MSVC 2019+ / Clang 亦可（C++17）。
- 全部为单文件编译（`mystl` 是头文件模板库，无独立 `.cpp` 需链接）。

Linux / macOS / Git Bash：

```bash
g++ -std=c++17 -O2 -Wall -Wextra -I. mystl/selftest.cpp -o selftest
g++ -std=c++17 -O2 -Wall -Wextra -I. exp/exp1/main.cpp -o exp1
g++ -std=c++17 -O2 -Wall -Wextra -I. exp/exp2/main.cpp -o exp2
g++ -std=c++17 -O2 -Wall -Wextra -I. exp/exp3/main.cpp -o exp3
g++ -std=c++17 -O2 -Wall -Wextra -I. exp/exp4/main.cpp -o exp4
```

Windows（MinGW，生成 `exp1.exe` 等）：把 `-o exp1` 写成 `-o exp1.exe` 即可；若 `exp4` 链接报 `GetProcessMemoryInfo` 未定义，在命令末加 `-lpsapi`（本机 MinGW 默认已可链接）。Linux 下 `exp4` 用 `getrusage` 取峰值内存，无需额外库。

## 3. 自编库 mystl 与验证入口

**验证入口**（先跑它，全部结构断言通过才继续）：

```bash
./selftest          # 输出逐结构 [PASS] 或 [FAIL]，结尾 "==== selftest: N passed, 0 failed ====\nALL PASS"
```

当前自检：**236 条断言全部通过**（vector、list、Stack/LinkedStack、Queue、Bitmap、BinTree、CompleteHeap、LeftistHeap、BST、AVL、SplayTree、RBTree、BTree、HashTable、SkipList、MatrixGraph/ListGraph（含 BFS、Dijkstra 矩阵版与堆版对照）、5 种排序各 4 类输入）。

| 模块 | 结构/算法 | 关键点 |
|---|---|---|
| `my_vector.h` | `vector<T>` | 2 倍扩容、拷贝/移动语义、`at()` 越界抛 `std::out_of_range` |
| `my_list.h` | `list<T>` | 双向循环链表、迭代器、insert/erase |
| `my_stack.h` | `Stack<T>`、`LinkedStack<T>` | 顺序栈（基于 vector）/ 链式栈（基于 list） |
| `my_queue.h` | `Queue<T>` | 循环数组，队满 2 倍扩容 |
| `my_bitmap.h` | `Bitmap` | 按位 set/reset/test/count、`pushBit`、`toString` |
| `my_bintree.h` | `BinTree<T>` | 结点池 + 下标链接，前/中/后序迭代遍历、树高 |
| `my_heap.h` | `CompleteHeap<T,Compare>` | 数组堆，`push/pop/top/build`，比较器可配置 |
| `my_leftist_heap.h` | `LeftistHeap<T,Compare>` | 左式堆，`merge` 维护 npl |
| `my_bst.h` | `BST<K>` | 结点池 + 空闲链表回收，删除用后继替换 |
| `my_avl.h` | `AVL<K>` | LL/RR/LR/RL 旋转，插入删除均再平衡 |
| `my_splay.h` | `SplayTree<K>` | 自顶向下 zig-zig/zig-zag 伸展，访问后到根 |
| `my_rbtree.h` | `RBTree<K>` | CLRS 哨兵 nil，插入/删除修复，`validate()` 校验红黑性质 |
| `my_btree.h` | `BTree<K,Compare,T>` | 最小度数 T，自顶向下分裂插入，中序遍历（删除未实现） |
| `my_hashtable.h` | `HashTable<K,V,Hash>` | 链地址法（桶为自编 list），装载因子 > 2 时倍增重散列 |
| `my_skiplist.h` | `SkipList<K,V>` | 固定种子随机层数（结果可复现），find/insert/erase/升序遍历 |
| `my_graph.h` | `MatrixGraph`、`ListGraph`、`bfs_path`、`dijkstra`、`dijkstra_heap`、`build_path` | 矩阵存当前与原始两份（支持封路/恢复）；BFS 用自编 Queue；Dijkstra 矩阵 O(V²) 与 邻接表+自编堆 O((V+E)logV) 两版 |
| `my_sort.h` | `insertion_sort`、`shell_sort`、`quick_sort`、`merge_sort`、`heap_sort`、`is_sorted` | 统一 `[first,last)+cmp`；希尔用 Hibbard `2^k−1`；快排三数取中 + 三路划分；归并稳定；堆排原地 |

约定：`Compare(a,b)==true` 表示 a 优先级更高/应排在 b 前；所有容器与算法内部不依赖任何 `std::` 容器或算法（仅 `<cstddef> <utility> <stdexcept> <string> <cstdint>` 等基础头）；`selftest.cpp` 作为测试工具使用 `std::vector/std::set/std::sort` 做对照。

## 4. 四个演示入口

### exp1 表达式计算器（`mystl::Stack` + 手写扫描器）

```bash
./exp1                                  # 内置演示：6+ 个算例对照表 + "2 + 3 * (4 - 1)" 逐步栈变化表
./exp1 exp/exp1/data/expressions.txt    # 逐行求值，每行输出数值或一条错误提示
./exp1 -i                               # 交互模式（单条错误后继续）
./exp1 --trace "2 + 3 * (4 - 1)"        # 单条表达式的栈变化
```

- 支持多位数、小数、空格、括号、二元 `+ - * /`，以及选做的一元 `+/-`（`2 * -(3 + 4) = -14`，数据包 `expressions.txt` 第 8 行已用到）。
- 优先级：括号 > 一元负号 > 乘除 > 加减；同级左结合（弹栈条件 `prec(栈顶) >= prec(当前)`）。
- 错误类型：`非法字符`、`数字格式错误`、`缺操作数`、`缺运算符`、`括号不匹配`、`除零错误`，均带列号或原因。
- `expressions.txt` 实际输出：`11`、`1`、`11`、`错误：除零错误（除数为 0）`、`错误：括号不匹配：缺少右括号（第 7 列）`、`错误：缺操作数（…表达式在运算符后结束）`、`错误：非法字符 'a'（第 5 列）`、`-14`。
- 数值输出格式 `%.10g`（`11` 显示 `11`，`1/3` 显示 `0.3333333333`，`-0` 归一为 `0`）。

### exp2 Huffman 文本编解码（`BinTree` + `CompleteHeap` + `Bitmap`）

```bash
./exp2                                                   # 内置演示：[1]aaabbc [2]aaaa [3]空语料 [4]未收录字母 [5]Avalon [6]training 语料
./exp2 exp/exp2/data/tiny_aaabbc.txt exp/exp2/data/tiny_aaabbc.txt   # 语料文件 + 待编码文本文件（取第一行）
./exp2 --freq exp/exp2/data/avalon_frequencies.txt "Dream!"          # 26 行频数建树
./exp2 --save exp/exp2/data/training_letters.txt code.txt            # 选做：码表写文件
./exp2 --load code.txt "Hello, World!"                               # 选做：读回码表编码+解码
./exp2 --decode code.txt bits.txt                                    # 选做：读回码表解码位串文件
```

- 统计：只认 A–Z/a–z 并转小写，仅频数 >0 建叶；单字母语料码字约定为 `0`。
- 优先队列比较：**频数小者优先，频数相同取生成序号小（先建）者优先**；同频选择不唯一 → 码字可能不同，但同一输入本程序输出确定。`aaabbc` 实际码表 `a 3 0 / b 2 11 / c 1 10`，位串 `000111110`，有效 9 位，解码 `aaabbc`。
- Avalon 26 项频数：合计 **6,801**、有效载荷 **28,550 位**（`Σ 频数×码长`，程序内对账并打印 `[OK]`）；`Dream!` → `dream`。
- 输出：码表 `字母 频数 码字`、`bits …`、`valid_bits …`、`decoded …`、`verify OK`。
- `--decode` 读入位串文件（可含 `bits 0101…` 行与 `valid_bits N` 行），能报：位串被截断、非法字符、`valid_bits` 越界、单字母码表出现 1。

### exp3 中国计量大学校园导航（`MatrixGraph` + `Queue` BFS + 矩阵 Dijkstra）

```bash
./exp3                                                   # 内置演示：同一进程内跑全部演示 + 不可达地图 + 选做对照
./exp3 exp/exp3/data/campus_map.txt                      # 交互：从标准输入读命令
./exp3 exp/exp3/data/campus_map.txt queries.txt          # 批处理命令文件
./exp3 --list exp/exp3/data/campus_map.txt               # 选做：distance 用邻接表 + 自编二叉堆
```

- 命令：`bfs <起点> <终点> [经停点]`、`distance <起点> <终点> [经停点]`、`close <u> <v>`、`open <u> <v>`、`quit`（`help` 列命令）。编号两位零填充，`1` 与 `01` 等价；`00`/越界/非数字 → `无效地点编号 xx`。
- 实测（与任务书一致）：BFS 01→08 `01→06→08` 2 段 440 米；Dijkstra 01→08 `01→09→30→08` 3 段 310 米；`distance 01 08 02` `01→02→04→09→30→08` 5 段 385 米；`close 09 30` 后两种查询都改走 `01→06→08` 440 米（反向 08→01 同步生效），`open 09 30` 后恢复 310 米；`02→02` 为 0 段 0 米；测试地图 `campus_map_unreachable.txt` 中 `01→15` 不可达。
- 封路只作用于当前进程后续查询；每次查询都按当前图重算；经停查询 = 两段最短路拼接，经停点在输出中只出现一次。
- 选做：`--list` 与演示末尾用 `ListGraph + CompleteHeap` 的 Dijkstra，与矩阵版逐条对照“一致”；演示打印空间开销（矩阵 32²×4 B（含备份 8,192 B） vs 邻接表 2×56×8 B + 表头）。

### exp4 百万条计量检测记录排序（`vector` + `my_sort.h` + `CompleteHeap`）

```bash
./exp4                                                   # 8 条记录演示：希尔逐趟 + 完整清单 + 统计量
./exp4 sort exp/exp4/data/readings_demo.txt sorted_demo.txt   # 导出完整清单（保留编号/工位/带符号误差）并输出统计量
./exp4 stats exp/exp4/data/benchmark/random_1000000.txt       # 只输出统计量
./exp4 bench exp/exp4/data/benchmark --csv bench_results.csv  # 九个基准 + 1 万条直接插入对照
./exp4 external exp/exp4/data/external/arrival_1000000.txt ext_1m.txt 100000   # 选做：外部排序
./exp4 external exp/exp4/data/external/arrival_10000000.txt ext_10m.txt 100000
```

- 排序键 `|err|` 升序，保留原记录与符号；相同 `|err|` 允许任意次序（`sort` 子命令用稳定归并）。
- 最近秩法：`k_p = ceil(p·n)`，整数实现 `k = (pct·n + 99) / 100`（`pct ∈ {50,95,99}`），取升序第 k 项；`OUT` 计 `|err| > 100`。
- 8 条演示：增量 7 → `4 1 7 2 6 3 5 8`；增量 3 → `2 1 3 4 6 7 5 8`；增量 1 → `1 2 3 4 5 6 7 8`；统计 `P50=4 P95=8 P99=8 MAX=8 OUT=0`；清单前三行 `8 / 2 2 -1 / 4 2 -2`。
- 统计量参考值（程序内自动对账，9 个基准 + 外排 1M/10M 全部 `[OK]`）：

| n | P50 | P95 | P99 | MAX | OUT |
|---|---|---|---|---|---|
| 10,000 | 41 | 115 | 157 | 1259 | 898 |
| 100,000 | 40 | 114 | 155 | 1321 | 8773 |
| 1,000,000 | 41 | 115 | 156 | 1332 | 88122 |
| 10,000,000（外排） | 41 | 115 | 156 | 1358 | 877498 |

- **计时口径**：`std::chrono::steady_clock` 只包住一次排序调用；读文件、复制原序列到工作向量、有序性校验、打印均在计时之外；每组重复 5 次取中位数（要求 ≥3 次）。
- **计数口径**：比较次数 = 比较器被调用次数；搬移次数 = 记录被拷贝/移动构造或赋值次数（`swap` 记为 3 次），全部算法统一；计数与计时分两遍独立运行（计时段不影响计时）。
- 基准结论（本机实测，供报告引用）：希尔比直接插入少 2 个数量级比较（1 万乱序：18.5 万 vs 2,495 万）；快排最快（100 万乱序 21.9 ms，希尔 77.0 ms、归并 56.8 ms、堆排 83.8 ms）；近乎有序时直接插入 0.043 ms 最快，快排仍 4.9 ms；归并搬移最规律且稳定，堆排比较/搬移都偏多。
- **选做外部排序**：每段最多 `runMax`（默认 100,000）条 → 段内 `quick_sort` → 二进制分段写盘（12 B/条）→ `CompleteHeap` k 路归并（每段堆中仅 1 条候选、每段 4096 条读缓冲）→ 文本输出（同 `sorted.txt` 格式）。实测 100 万 = 10 段（阶段一 68 ms + 阶段二 149 ms，总计约 0.22 s），1,000 万 = 100 段（约 0.60 s + 1.64 s ≈ 2.24 s），进程峰值内存约 17 MB，临时分段 120,000,000 B（114 MiB）；输出条数、整体有序、统计量均自动校验并打印 `[OK]`。

## 5. 实验与 mystl 对应关系

| 实验 | 使用的 mystl 结构/算法 |
|---|---|
| exp1 | `Stack<double>` 值栈、`Stack<char>` 运算符栈、`vector`（内部） |
| exp2 | `BinTree`（Huffman 树，结点池）、`CompleteHeap`（最小堆建树）、`Bitmap`（位串 + 有效位数）、`Stack`（遍历） |
| exp3 | `MatrixGraph`（当前 + 原始矩阵）、`ListGraph`（选做）、`Queue`（BFS）、`Stack`（路径逆序还原）、`bfs_path`/`dijkstra`/`dijkstra_heap`/`build_path`、`CompleteHeap`（选做堆） |
| exp4 | `vector<Record>`、`quick_sort`/`shell_sort`/`merge_sort`/`heap_sort`/`insertion_sort`、`is_sorted`、`CompleteHeap`（外排 k 路归并）、`Less` |

应用层未使用任何 `std::` 容器或算法（`std::string`、文件流、`chrono`、`filesystem`、测试核对除外）。

## 6. 提交说明

- 入库内容：`README.md`、`.gitignore`、`mystl/*.h`、`mystl/selftest.cpp`、`exp/expN/main.cpp`、`exp/expN/data/` 小样本、四份 `report.pdf`（按教师模板撰写后放入 `exp/expN/report.pdf`）。
- **不入库**：任何 `.o .obj .exe .dll .a .lib .pdb .ilk`、`build/ Debug/ Release/ .vs/ *.sln *.vcxproj`、`benchmark/`、`external/` 大规模数据、运行产生的 `sorted*.txt`、`bench_results.csv`、外排临时分段。
- 提交前可自查：`git ls-files` 中不应出现二进制/工程文件；从全新 clone 目录按本 README 第 2 节命令编译四个入口并解压数据包到 `exp/` 后，四个无参演示与 `selftest` 应全部通过。
