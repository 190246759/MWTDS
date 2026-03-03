/*
 * Minimum Weight Total Dominating Set (MWTDS) solver (DCR-RW style local search)
 *
 * Core ideas:
 *  - Greedy construction (init_best)
 *  - Dynamic scoring + configuration checking (cs[].config)
 *  - Tabu for removed vertices (tabu_list)
 *  - Diversification via random perturbation (random_change_cs_state)
 *
 * Usage:
 *   ./mwtds <instance> <seed> <max_steps> <time_limit_sec> <wp>
 */

#include "tds043.h"
int uncover_num;
int count_num = 0;
int sum_weight = INT_MAX;
double real_time;
double coftime;
double wp1;
double weight_factor=1.0;
double growth_factor = 5.0;
double sigma = 5.0;
int found_best=0;

void init()
{
    int i;
    best_value = INT_MAX; // 取最大值
    uncover_num = vertex_num;
    tabu_list.clear();
}

// void print_best_weight() {
//     int weight = weight_C();
//     printf("Iteration %d: Best solution weight = %d\n", step, weight);
// }

inline int compare_without_weight(int s1, int c1, int s2, int c2)
{ // 乘法比除法的运算速度快。比较两个候选解的cost和score的比值，因为乘法比除法运算速度快，所以使用将除法改成乘法的形式
    if (c1 == c2)
    {
        if (s1 > s2)
            return 1;
        else if (s1 == s2)
            return 0;
        else
            return -1;
    } // 如果cost相等，那么直接比较score值即可
    long long t1 = s1, t2 = s2;
    t1 = t1 * c2;
    t2 = t2 * c1;
    if (t1 > t2)
        return 1;
    else if (t1 == t2)
        return 0;
    else
        return -1;
}

inline int compare_with_weight(int s1, int c1, int w1, int s2, int c2, int w2)
{
    long long t1 = s1, t2 = s2;
    t1 = t1 * c2 * (w2*weight_factor);
    t2 = t2 * c1 * (w1*weight_factor);
    if (t1 > t2)
        return 1;
    else if (t1 == t2)
        return 0;
    else
        return -1;
}

int check()
{ // check if the solution is a correct cover，
    int i, j, k;
    int t[MAXR];
    memset(t, 0, MAXR * sizeof(int)); // 将已开辟内存空间 t 的首 MAXR 个字节的值设为值 0
    for (j = 0; j < vertex_num; j++)
    {
        if (best_sol[j] == 0)
            continue;
        t[j] = 1; // 将所有在解中的顶点都在t[]数组中设置为1
        for (k = 0; k < vertex_neightbourNum[j]; k++)
        {
            t[vertex[j][k]] = 1; // 将j的邻接点都置一
        } // 将t[]中所有点的邻居点也在相应位置设置为1
    }
    for (i = 0; i < vertex_num; i++)
    {
        if (vertex_neightbourNum[i] && !t[i])
            return 0;
    } // 进行检测，遍历所有顶点，如果某个顶点有邻居且在数组t中的对应位置为0，则返回0
    return 1; // 否则返回1代表解正确
}

void random_change_cs_state(Vertex_information *cs, int vertex_num)
{
    // 计算需要改变状态的顶点数量
    int num_to_change = vertex_num * 0.1; // 10% 的顶点数量

    // 随机选择要改变状态的顶点，并改变其状态
    for (int i = 0; i < num_to_change; i++)
    {
        // 随机选择一个顶点索引
        int vertex_index = rand() % vertex_num;

        if (cs[vertex_index].is_in_c == 0)
        {
            add(vertex_index); // 调用add函数
        }
        else if (cs[vertex_index].is_in_c == 1)
        {
            remove(vertex_index); // 调用remove函数
        }
    }
}

// void change_cs_score_cost(Vertex_information *cs,float change_parameter){
//     for(int i=0;i<vertex_num;i++){
//         cs[i].cost = cs[i].cost * change_parameter;
//         cs[i].score = cs[i].score * change_parameter;
//     }

// }

int total_check()
{
    int i, j, k;
    int t[MAXR];
    memset(t, 0, MAXR * sizeof(int)); // t数组初始化为1
    for (i = 0; i < vertex_num; i++)
    {
        for (k = 0; k < vertex_neightbourNum[i]; k++)
        {
            if (best_sol[vertex[i][k]] == 1)
            {
                t[i] = 1;
                break;
            }
        }

    } // 如果在解中值为1，则在t数组对应位置也为1
    for (i = 0; i < vertex_num; i++)
    {
        if (t[i] == 0)
            return 0;
    } // 遍历所有顶点，如果在数组t中值为0，则return 0
    return 1; // 否则return 1
}

void init_best()
{
    int cnt;
    int i, j, k, l, jj;
    int sr, ct, wt;
    while (uncover_num > 0)
    {
        cnt = 0; // 计数
        sr = INT_MIN;
        ct = 1;
        for (j = 0; j < vertex_num; j++)
        {
            if (cs[j].is_in_c)
                continue; // 找到分数最大的顶点
            // if(cs[j].must_in_c){add(j);continue;}
            // if(cs[j].must_not_in_c) continue;
            k = compare_without_weight(sr, ct, cs[j].score, cs[j].cost);
            if (sr == INT_MIN || k < 0)
            {
                sr = cs[j].score;
                ct = cs[j].cost;
                wt = cs[j].weight;
                best_array[0] = j;
                cnt = 1; // 如果只有一个最佳点则添加
            }
            else if (k == 0)
            {
                best_array[cnt++] = j;
            } // 如果有多个最佳点，则全部存入best_array中
        }
        // if(cnt>0){
        //     l=rand()%cnt;
        //     add(best_array[l]);
        // }//随机选择一个进行添加
        if (cnt > 0)
        {
            int min_weight_index = -1;
            int min_weight = INT_MAX;
            for (int m = 0; m < cnt; m++)
            {
                int index = best_array[m];
                if (cs[index].weight < min_weight)
                {
                    min_weight = cs[index].weight;
                    min_weight_index = index;
                }
            }
            if (min_weight_index != -1)
            {
                add(min_weight_index);
            }
            else
            {
                l = rand() % cnt;
                add(best_array[l]);
            }
        } // 如果有多个最佳顶点，选择weight值最小的添加
    }
    // pruning();
    update_best_sol(); // 更新最优解情况
    if (total_check() == 0)
    {
        printf("initial wrong\n");
        exit(0);
    } // 检查
    printf("initial solution:%d\n", best_value);
}

void add(int c)
{
    int i, j, k, t, cnt, s, ii, jj, ix, h, l;
    cs[c].is_in_c = 1;          // 将点c是否在解中的状态改变为是
    cs[c].score = -cs[c].score; // 因为c已经在解中，所以c的score值为负
    // printf("add : %d  %d\n", c, cs[c].score);
    /*if( cs[c].num_in_c==0)
     uncover_num--;*/

    for (h = 0; h < vertex_neightbourNum[c]; h++)
    {                     // h为遍历c的邻居点的计数器
        i = vertex[c][h]; // i为c点的邻居

        if (cs[i].num_in_c == 1 && cs[i].is_in_c == 1)
        {                  // 如果i被加入到解中1次且i在解中
            uncover_num--; // 未覆盖数-1
        }

        if (cs[i].num_in_c == 0) // 如果i被加入到解中0次
            uncover_num--;       // 未覆盖数-1

        cs[i].num_in_c++;
        cnt = 0;

        cs[i].config = 1;
        for (l = 0; l < vertex_neightbourNum[i]; l++)
        {                     // l为遍历i的邻居节点的计数器
            j = vertex[i][l]; // j为i点的邻居
            if (j == c)
                continue;
            if (cs[j].is_in_c == 1)
            {
                s = j;
                cnt++;
            }
            cs[j].config = 2;
        }
        if (cs[i].is_in_c == 1)
        {
            // s=i;
            cnt++;
        }

        if (cnt == 0)
        {                                    // c is the first one covering this row in C
            cs[i].score -= vertex_weight[i]; ////////////////
            // printf("%d %d\n",i,cs[i].score);
            for (l = 0; l < vertex_neightbourNum[i]; l++)
            {
                j = vertex[i][l];
                if (j == c)
                    continue;
                cs[j].score -= vertex_weight[i]; // 候选解中不覆盖这个变量，所以当覆盖之后，所以以前覆盖这个变量的集合score取值必须减去这个变量
            }
        }
        else if (cnt == 1 && cs[i].is_in_c == 1)
        {                                    // c is second one covering this row in C
            cs[i].score += vertex_weight[i]; // 候选解中覆盖这个变量一次，所以加入这个集合以后，所以以前覆盖这个变量的集合score取值必须加上这个变量
            // printf("%d %d\n",i,cs[i].score);
            for (l = 0; l < vertex_neightbourNum[i]; l++)
            {
                j = vertex[i][l];
                if (j == c)
                    continue;
                cs[j].score -= vertex_weight[i]; // 候选解中不覆盖这个变量，所以当覆盖之后，所以以前覆盖这个变量的集合score取值必须减去这个变量
            }
        }
        else if (cnt == 1 && cs[i].is_in_c == 0)
        {
            cs[s].score += vertex_weight[i];
            // printf("s:%d %d\n",s,i);
            // printf("%d %d\n",s,cs[s].score);
        }
        else if (cnt == 2 && cs[i].is_in_c == 1)
        {
            cs[s].score += vertex_weight[i];
        }
    }
    cs[c].num_in_c++;
}

void remove(int c)
{
    cs[c].is_in_c = 0;
    cs[c].score = -cs[c].score;
    cs[c].config = 0;
    // printf("remove :%d  %d\n",c,cs[c].weight);
    /*if( cs[c].num_in_c==1)
     uncover_num++;*/

    int i, j, k, t, cnt, s, h, l;
    for (h = 0; h < vertex_neightbourNum[c]; h++)
    {
        i = vertex[c][h];

        if (cs[i].num_in_c == 2 && cs[i].is_in_c == 1)
        {
            uncover_num++;
        }
        if (cs[i].num_in_c == 1)
            uncover_num++;

        cs[i].num_in_c--;
        cnt = 0;

        cs[i].config = 1;
        for (l = 0; l < vertex_neightbourNum[i]; l++)
        {
            j = vertex[i][l];
            if (j == c)
                continue;
            if (cs[j].is_in_c)
            {
                cnt++;
                s = j;
            }
            cs[j].config = 2;
        }
        if (cs[i].is_in_c)
        {
            // s=i;
            cnt++;
        }
        if (cnt == 0)
        {
            cs[i].score += vertex_weight[i];
            // printf("%d %d\n",i,cs[i].score);
            for (l = 0; l < vertex_neightbourNum[i]; l++)
            {
                j = vertex[i][l];
                if (j == c)
                    continue;
                cs[j].score += vertex_weight[i];
                // printf("%d %d\n",j,cs[j].score);
            }
        }
        else if (cnt == 1 && cs[i].is_in_c == 1)
        {
            cs[i].score -= vertex_weight[i];
            // printf("%d %d\n",i,cs[i].score);
            for (l = 0; l < vertex_neightbourNum[i]; l++)
            {
                j = vertex[i][l];
                if (j == c)
                    continue;
                cs[j].score += vertex_weight[i]; // 候选解中不覆盖这个变量，所以当覆盖之后，所以以前覆盖这个变量的集合score取值必须减去这个变量
                // printf("%d %d\n",j,cs[j].score);
            }
        }
        else if (cnt == 1 && cs[i].is_in_c == 0)
        {
            cs[s].score -= vertex_weight[i];
            // printf("%d %d\n",s,cs[s].score);
        }
        else if (cnt == 2 && cs[i].is_in_c == 1)
        {
            cs[s].score -= vertex_weight[i];
        }
    }
    cs[c].num_in_c--;
}

int in_tabu(int i)
{
    return tabu_list.find(i) != tabu_list.end();
} // 检测是否在tabu列表中

int state = 0;

int find_best_in_c(int allowTabu)
{
    int i, maxc, j, k;
    int sr = INT_MIN, ct = 1, wt = 1;
    state = 0;
    for (i = 0; i < vertex_num; i++)
    {
        if (!cs[i].is_in_c)
            continue;
        if (allowTabu && in_tabu(i))
            continue;
        state = 1;
        k = compare_with_weight(sr, ct, wt, cs[i].score, cs[i].cost, cs[i].weight);
        if (sr == INT_MIN || k < 0)
        {
            sr = cs[i].score;
            ct = cs[i].cost;
            wt = cs[i].weight;
            maxc = i;
        }
        else if (k == 0)
        {
            if (cs[maxc].time_stamp > cs[i].time_stamp)
            {
                maxc = i;
            }
        }
    }
    return maxc;
}

void uncov_r_weight_inc()
{
    int i, j, h;
    sum_weight = 0;
    for (i = 0; i < vertex_num; i++)
    {
        if (cs[i].num_in_c == 0)
        {
            vertex_weight[i] += 1;
            cs[i].score += 1;
            for (h = 0; h < vertex_neightbourNum[i]; h++)
            {
                j = vertex[i][h];
                cs[j].score += 1;
            }
        }
        sum_weight += vertex_weight[i];
    }
}

void localsearch(int maxStep)
{
    step = 1;
    int random_change_step = 1;
    int i, j, k, h, l;
    int best_in_c;
    int maxc;
    double p;
    int index_rand;

    int min_weight = INT_MAX;
    int min_weight_vertices[MAXR]; // 存储最小权重的顶点
    int num_min_weight = 0;        // 最小权重顶点的数量
    
    while (step <= maxStep)
    {
        /*for(i=0;i<vertex_num;i++){
         printf("%d %d %d\n",i, cs[i].is_in_c, cs[i].score);
         }*/
        // printf("local\n");
        //printf("value:%d  step:%d\n",best_value,step);
        if (uncover_num == 0)
        {
            update_best_sol();
            
            if (best_value == found_best)
            {
                printf("optimum found\n");
                //printf("value:%d  step:%d\n",best_value,step);
                break;
            }
            maxc = find_best_in_c(0); // 寻找成本最低的顶点
            remove(maxc);             // 移除
            // printf("remove :%d  %d\n",maxc,cs[maxc].is_in_c);
            continue;
        }
        
        best_in_c = find_best_in_c(1);

        if (state == 0)
            best_in_c = find_best_in_c(0);
        // printf("best in c=%d\n",cs[best_in_c].weight);
        remove(best_in_c);
        tabu_list.clear();
        cs[best_in_c].time_stamp = step;
        while (uncover_num > 0)
        {
            // if(cost>=best_value-1) break;
            //        k=rand()%uncover_num;
            //        i=uncover[k];

            int sr = INT_MIN, ct, wt;
            maxc = 0;
            p = (rand() % 100) * 0.01;
            // printf("%f\n",p);
            if (p < wp1)
            {
                index_rand = rand() % vertex_num;
                while (1)
                {
                    if (cs[index_rand].is_in_c == 0)
                        break;
                    // if(cs[index_rand].must_not_in_c==1) break;
                    index_rand = (index_rand + 1) % vertex_num;
                }
                maxc = index_rand;
                // printf("%frandom\n",p);
            }
            else
            {
                for (j = 0; j < vertex_num; j++)
                {
                    if (cs[j].is_in_c == 1)
                        continue;
                    if (cs[j].config == 0)
                        continue;

                    k = compare_with_weight(sr, ct, wt, cs[j].score, cs[j].cost, cs[j].weight);
                    if (sr == INT_MIN || k < 0)
                    {
                        sr = cs[j].score;
                        ct = cs[j].cost;
                        wt = cs[j].weight;
                        maxc = j;
                    }
                    else if (k == 0 && cs[maxc].config == 1 && cs[j].config == 2)
                    {
                        maxc = j;
                    }
                    else if (k == 0 && cs[maxc].config == cs[j].config && cs[maxc].time_stamp >= cs[j].time_stamp)
                    {
                        //       else if(k==0&&cs[maxc].time_stamp>=cs[j].time_stamp){
                        maxc = j;
                    }
                }
            }
            int weight = weight_C();
            // printf("before add%d\n",weight);
            if (weight + cs[maxc].weight >= best_value)
                break;
            add(maxc);
            // printf("add vertex   _______code:%d   score:%d   cost:%d   weight:%d\n",maxc,cs[maxc].score,cs[maxc].cost,cs[maxc].weight);
            // printf("after add%d\n",weight_C());

            // printf("add :%d  %d\n",maxc,cs[maxc].is_in_c);
            // printf("add :%d  %d\n",maxc,cs[maxc].weight);
            tabu_list.insert(maxc);

            cs[maxc].time_stamp = step;
            uncov_r_weight_inc();
        }
        // printf("pruning\n");
        // pruning();
        // printf("best_value:%d\n",best_value);

        if (random_change_step == total_step / 10 && weight_C() >= best_value)
        {
            random_change_cs_state(cs, vertex_num);
            // change_cs_score_cost(cs,0.3);
            random_change_step = 0;
            printf("random change\n");
        }
        else
            random_change_step++;
        // printf("weight_C:%d   best_value:%d\n",weight_C()+cs[maxc].weight,best_value);
        // printf("random change step:%d\n",random_change_step);
        step++;
        //weight_factor = 1.0 + growth_factor / (1.0 + exp(-sigma * ((step / (double)total_step) - 0.5)));
        // if(total_check()) print_best_weight();
        //      printf("uncover_num=%d\n",uncover_num);
        if (step >= total_step)
            break;
        times(&finish);
        double finish_time = double(finish.tms_utime - start.tms_utime + finish.tms_stime - start.tms_stime) / sysconf(_SC_CLK_TCK);
        finish_time = round(finish_time * 100) / 100.0;
        // printf("finish_time=%.2lf\n",finish_time);
        if (finish_time > coftime)
            break;
    }
}

int cost_C()
{ // 候选解的代价
    int s = 0, j;
    count_num = 0;
    for (j = 0; j < vertex_num; j++)
    {
        if (cs[j].is_in_c)
        {
            s += cs[j].cost;
            count_num++;
        }
    }
    return s;
} // 计算解中每个顶点的cost

int weight_C()
{
    int sumWeight = 0, j = 0;
    count_num = 0;
    for (j = 0; j < vertex_num; j++)
    {
        if (cs[j].is_in_c)
        {
            sumWeight += cs[j].weight;
            count_num++;
        }
    }
    return sumWeight;
}

void update_best_sol()
{ // 更新最优解
    int i, j;
    int w = weight_C(); // 计算当前解的weight值
    if (w < best_value)
    {
        
        times(&finish);
        real_time = double(finish.tms_utime - start.tms_utime + finish.tms_stime - start.tms_stime) / sysconf(_SC_CLK_TCK);
        real_time = round(real_time * 100) / 100.0;

        best_value = w;
        
        for (j = 0; j < vertex_num; j++)
        {
            best_sol[j] = 0;
            if (cs[j].is_in_c)
            {
                best_sol[j] = 1;
            }
        }
        if (total_check() == 0)
        {
            printf("wrong\n");
            exit(0);
        }
        //printf("value:%d  step:%d\n",best_value,step);
        double finish_time = double(finish.tms_utime - start.tms_utime + finish.tms_stime - start.tms_stime) / sysconf(_SC_CLK_TCK);
        finish_time = round(finish_time * 100) / 100.0;
    }
}
// // 多次实验主函数
// int main(int argc, char *argv[])
// {

//     if (argc < 5)
//     {
//         printf("input wrong\n");
//         return 0;
//     }
//     //build_instance_DIMACS(argv[1]);
//     //build_instance_t(argv[1]);
//      build_instance(argv[1]);
//     // build_instance_UDG(argv[1]);
//     // build_instance_ins(argv[1]);
//     printf("%s ;", argv[1]);
//     seed = atoi(argv[2]);
//     total_step = atoi(argv[3]);
//     coftime = atof(argv[4]);
//     wp1 = atof(argv[5]);

//     int total_best_value = 0;        // 用于计算最优解的总和
//     double total_time = 0.0;         // 用于计算总时间
//     int best_value_global = INT_MAX; // 全局最优解
//     double min_time = DBL_MAX;       // 最短时间

//     for (int seed = 1; seed < 11; seed++)
//     {
//         build_instance(argv[1]);
//         srand(seed);
//         // printf("Experiment with seed = %d\n", seed);

//         // 初始化问题
//         init();
//         init_best();
//         times(&start);
//         start_time = start.tms_utime + start.tms_stime;

//         // 运行局部搜索算法
//         localsearch(total_step);

//         times(&finish);
//         double finish_time = double(finish.tms_utime - start.tms_utime + finish.tms_stime - start.tms_stime) / sysconf(_SC_CLK_TCK);
//         finish_time = round(finish_time * 100) / 100.0;

//         // 更新总时间和最优解
//         total_time += finish_time;
//         total_best_value += best_value;
//         if (best_value < best_value_global)
//         {
//             best_value_global = best_value;
//         }
//         if (finish_time < min_time)
//         {
//             min_time = finish_time;
//         }

//         // 输出本次实验的结果
//         // printf("Seed: %d, best_value: %d, finish_time: %.2f seconds\n", seed, best_value, finish_time);
//         // printf("---------------------------------------------------------------------------------------------------------------------\n");

//         // 检查解是否有效
//         if (!total_check())
//         {
//             printf("wrong answer\n");
//             free_all();
//             return 0;
//         }

//         // 释放内存，准备下次实验
//         free_all();
//     }

//     // 计算平均最优解和平均时间
//     double avg_best_value = total_best_value / 10.0;
//     double avg_time = total_time / 10.0;
//     // 输出实验的汇总结果
//     printf("Global best value: %d\n", best_value_global);
//     printf("Average best value: %.2f\n", avg_best_value);
//     printf("Shortest time: %.2f seconds\n", min_time);
//     printf("Average time: %.2f seconds\n", avg_time);
//     return 0;
// }


//测试输出主函数
// int main(int argc, char *argv[])
// {
//     build_instance_UDG(argv[1]);
//     free_all();
//     return 0;
// }



// best_value_global_test

// int main(int argc, char *argv[])
// {
//     if (argc < 5)
//     {
//         printf("input wrong\n");
//         return 0;
//     }

//     build_instance(argv[1]);

//     printf("%s ;", argv[1]);
//     total_step = atoi(argv[2]);
//     coftime = atof(argv[3]);
//     wp1 = atof(argv[4]);

//     int total_best_value = 0;        // 用于计算最优解的总和
//     double total_time = 0.0;         // 用于计算总时间
//     int best_value_global = INT_MAX; // 全局最优解
//     double min_time = DBL_MAX;       // 最短时间
//     int best_seed = -1;              // 用于记录全局最优解对应的种子值
//     int valid_experiments = 0;       // 记录有效的实验次数

//     struct tms start, finish;        // 用于测量时间

//     for (int seed = 1; seed <= 1000; seed++) // 1000次实验
//     {
//         build_instance(argv[1]);
//         srand(seed); // 使用当前种子值初始化随机数生成器

//         // 初始化问题
//         init();
//         init_best();
//         times(&start);

//         // 运行局部搜索算法
//         localsearch(total_step);

//         times(&finish);
//         double finish_time = (finish.tms_utime - start.tms_utime + finish.tms_stime - start.tms_stime) / sysconf(_SC_CLK_TCK);
//         finish_time = round(finish_time * 100) / 100.0;



//         // 更新总时间和最优解
//         total_time += finish_time;
//         total_best_value += best_value;
//         valid_experiments++; // 增加有效实验次数

//         if (best_value < best_value_global)
//         {
//             best_value_global = best_value;
//             best_seed = seed; // 更新全局最优解对应的种子值
//         }

//         if (finish_time < min_time)
//         {
//             min_time = finish_time;
//         }

//         // 释放内存，准备下次实验
//         free_all();
//     }

//     // 如果没有有效的实验，直接返回
//     if (valid_experiments == 0)
//     {
//         printf("No valid experiments were completed.\n");
//         return 0;
//     }

//     // 计算平均最优解和平均时间
//     double avg_best_value = (double)total_best_value / valid_experiments;
//     double avg_time = total_time / valid_experiments;

//     // 输出实验的汇总结果
//     printf("Global best value: %d (Seed: %d)\n", best_value_global, best_seed);
//     printf("Average best value: %.2f\n", avg_best_value);
//     printf("Shortest time: %.2f seconds\n", min_time);
//     printf("Average time: %.2f seconds\n", avg_time);
//     return 0;
// }

int main(int argc, char *argv[])
{
    if (argc < 6)
    {
        printf("Usage: %s <instance> <seed> <max_steps> <time_limit_sec> <wp>\n", argv[0]);
        return 0;
    }

    const char* instance = argv[1];
    seed = atoi(argv[2]);
    total_step = atoi(argv[3]);
    coftime = atof(argv[4]);
    wp1 = atof(argv[5]);

    srand(seed);

    // choose ONE builder depending on your instance format
    // build_instance((char*)instance);
    build_instance_DIMACS((char*)instance);
    // build_instance_UDG((char*)instance);
    // build_instance_ins((char*)instance);

    init();
    init_best();

    times(&start);
    start_time = start.tms_utime + start.tms_stime;

    localsearch(total_step);

    times(&finish);
    double finish_time = double(finish.tms_utime - start.tms_utime + finish.tms_stime - start.tms_stime) / sysconf(_SC_CLK_TCK);
    finish_time = round(finish_time * 100) / 100.0;

    if (!total_check())
    {
        printf("Error: infeasible solution.\n");
        free_all();
        return 0;
    }

    printf("Instance: %s\n", instance);
    printf("Best weight: %d\n", best_value);
    printf("Time: %.2f sec\n", finish_time);

    free_all();
    return 0;
}