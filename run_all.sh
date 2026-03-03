# ===============================================================
# Batch Evaluation Script for MWTDS Solver (DIMACS Instances)
# ===============================================================
#
# This script is designed to work with the **multi-run main()**
# version of the MWTDS solver, i.e., the main function that:
#
#   - Executes multiple independent runs (different random seeds)
#   - Prints summary statistics in the following format:
#
#       Global best value: <int>
#       Average best value: <float>
#       Shortest time: <float> seconds
#       Average time: <float> seconds
#
# The script parses these three key lines:
#
#   - "Global best value:"
#   - "Average best value:"
#   - "Average time:"
#
# and extracts the numerical results automatically.
#
# ---------------------------------------------------------------
# What this script does:
#
# 1. Iterates over all .mis files inside ./dimacs1/
# 2. Runs the solver once per file
# 3. Captures the solver output
# 4. Detects invalid runs (contains "wrong")
# 5. Extracts:
#       - Global best value
#       - Average best value
#       - Average runtime
# 6. Appends results into output.txt in tabular format
#
# ---------------------------------------------------------------
# Important:
#
# - This script assumes the solver executable is ./a.out
# - It assumes the solver uses the MULTI-RUN experimental main()
# - If you switch to a single-run main(), this script will NOT work
#   unless you modify the output parsing logic.
#
# ===============================================================

#!/bin/bash

# 输出结果到 output.txt
output_file="output.txt"

# 创建表头
echo -e "File Name\tBest Value\tAvg Value\tAvg Time" > "$output_file"
echo -e "------------------------------------------------------------" >> "$output_file"

# 遍历 dimacs1 文件夹下的所有 .mis 文件
for file in ./dimacs1/*.mis
do
    echo "Processing $file ..."

    # 进行一次实验，并捕获输出
    result=$(./a.out "$file" 1 10000 100 0.15)

    # 打印程序输出用于调试
    echo "Program output:"
    echo "$result"

    # 检查输出是否包含 "wrong"
    if echo "$result" | grep -q "wrong"; then
        # 如果包含，记录为 wrong
        printf "%-15s\t%-11s\t%-9s\t%-9s\n" "$(basename "$file")" "wrong" "wrong" "wrong" >> "$output_file"
        echo "Result for $file: wrong"
        echo "Finished processing $file"
        echo "--------------------------------"
        continue # 跳过当前实验
    fi

    # 提取结果
    best_value_global=$(echo "$result" | grep "Global best value:" | awk -F ': ' '{print $2}' | awk '{print $1}')
    avg_best_value=$(echo "$result" | grep "Average best value:" | awk -F ': ' '{print $2}' | awk '{print $1}')
    avg_time=$(echo "$result" | grep "Average time:" | awk -F ': ' '{print $2}' | awk '{print $1}')

    # 打印提取的值用于调试
    echo "Extracted Values:"
    echo "Best Value Global: $best_value_global"
    echo "Average Best Value: $avg_best_value"
    echo "Average Time: $avg_time"

    # 检查提取的值是否有效
    if [[ -z "$best_value_global" || -z "$avg_best_value" || -z "$avg_time" ]]; then
        printf "%-15s\t%-11s\t%-9s\t%-9s\n" "$(basename "$file")" "wrong" "wrong" "wrong" >> "$output_file"
        echo "Invalid values extracted for $file."
        echo "Finished processing $file"
        echo "--------------------------------"
        continue
    fi

    # 将结果以表格格式追加到文件中
    printf "%-15s\t%-11d\t%-9.2f\t%-9.2f\n" "$(basename "$file")" "$best_value_global" "$avg_best_value" "$avg_time" >> "$output_file"
    
    echo "Finished processing $file"
    echo "--------------------------------"
done
