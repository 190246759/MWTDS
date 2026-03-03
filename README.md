DCR-RW
Local Search Solver for Minimum Weight Total Dominating Set
最小加权全支配集问题的局部搜索算法实现
📌 Project Overview ｜项目简介
🇬🇧 English

This repository provides a C++ implementation of a local search framework for solving the Minimum Weight Total Dominating Set (MWTDS) problem on undirected graphs.

The solver integrates dynamic scoring, configuration checking, tabu strategy, and diversification mechanisms. It is designed for:

Large-scale benchmark evaluation

Multi-run statistical experiments

Reproducible combinatorial optimization research

All benchmark instances used in the experiments are included in this repository to ensure full reproducibility.

🇨🇳 中文

本项目实现了一个用于求解最小加权全支配集（MWTDS）问题的 C++ 局部搜索算法框架。

算法融合了动态评分机制、配置检测策略、禁忌机制以及扰动策略，适用于：

大规模基准图实验

多随机种子统计测试

可复现的组合优化研究

本仓库包含完整实验数据，以保证实验结果的可复现性。

🚀 Algorithm Features ｜算法特点

Greedy construction of initial feasible solution

Dynamic score updating mechanism

Configuration checking strategy

Tabu-based removal control

Weight increment strategy for uncovered vertices

Random perturbation for diversification

Multi-run experimental statistics

Search process:

Greedy Construction
        ↓
Local Improvement
        ↓
Diversification
        ↓
Update Best Solution
        ↓
Repeat until cutoff
📂 Supported Input Formats ｜支持的输入格式

The solver supports multiple graph formats.

1️⃣ DIMACS (Primary Format)
p edge <n_vertices> <n_edges>
e u v

Default builder:

build_instance_DIMACS(file);
2️⃣ General Graph Format (Matrix + WEIGHTS)

Builder:

build_instance(file);
3️⃣ UDG Format

Builder:

build_instance_UDG(file);
4️⃣ INS Custom Format
<n_vertices> <n_edges>
u v w

Builder:

build_instance_ins(file);

To switch formats, modify the builder call inside main().

💻 Runtime Environment ｜运行环境

Tested Environment:

Ubuntu 20.04 / 22.04

g++ 9+ / 11+

C++17

x86_64 architecture

No external dependencies

The project is fully self-contained.

🛠 Compilation ｜编译方法

Single file:

g++ -O3 -std=c++17 main.cpp -o mwtds

Multiple files:

g++ -O3 -std=c++17 solver.cpp instance_builder.cpp -o mwtds

Recommended: use -O3 optimization flag.

▶️ Usage ｜使用方法
Single Instance Run
./mwtds <instance_file> <seed_start> <max_steps> <time_limit_sec> <wp>

Example:

./mwtds brock200_2.mis 1 1000000 100 0.15

Parameter Description:

instance_file – input graph file

seed_start – starting random seed

max_steps – maximum search iterations

time_limit_sec – time cutoff per run

wp – random walk probability

📊 Batch Evaluation ｜批量实验

Run:

bash run_all.sh

The script:

Iterates over all .mis files

Executes multi-run experiments

Extracts:

Global best value

Average best value

Average time

Writes results to output.txt

⚠ The batch script requires the multi-run main() version.

Expected output format:

Global best value: <int>
Average best value: <float>
Shortest time: <float> seconds
Average time: <float> seconds
⚡ Performance Notes ｜性能说明

Compile with -O3

For large instances:

max_steps ≥ 1e6 recommended

time_limit ≥ 100 seconds recommended

Runtime may vary across machines

👤 Author ｜作者

Wenlong You
M.S. in Computer Science

Research Interests:

Combinatorial Optimization

Local Search

Graph Algorithms