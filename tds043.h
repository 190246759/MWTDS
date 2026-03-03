/*
 * Graph Loader / Instance Builder for MWTDS
 *
 * This module parses benchmark instances and builds adjacency lists:
 *   - DIMACS edge list format (build_instance_DIMACS)
 *   - Matrix-like format with a WEIGHTS section (build_instance)
 *   - UDG format with explicit vertex weights (build_instance_UDG)
 *   - Custom .ins-like format: (n, m) + weighted edges (build_instance_ins)
 *
 * Core data structures:
 *   - vertex_num: number of vertices
 *   - vertex[i]: adjacency list of vertex i
 *   - vertex_neightbourNum[i]: degree of vertex i
 *   - cs[i].weight: vertex weight (read from file or generated)
 *
 * Note: Public-facing logs and interfaces are in English for readability.
 */

#include <iostream>
#include <fstream>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <limits.h>
#include <float.h>
#include <assert.h>
#include <memory.h>
#include <sys/times.h>
#include <unistd.h>
#include <math.h>
#include <set>
#include <algorithm>
#include <utility>
#define MAXC 1000000
#define MAXR 500000
// #define INT_MAX 1000000
using namespace std;
typedef struct Vertex_information
{
    int score;
    int time_stamp; // 时间步
    int config;     // 配置检测
    char is_in_c;
    int cost;
    int must_in_c;
    int must_not_in_c;
    int num_in_c; // 候选解中支配该点的个数
    int weight;   // 顶点权重
} Vertex_information;

double parameter_thre;
double parameter_decrese;

Vertex_information cs[MAXC]; // 集合

tms start, finish;
int start_time;

char e;
int seed;
int BEST;
double time_limit;
int step;
int total_step;
int best_array[MAXC];
int best_value;
set<int> tabu_list;

int vertex_num; // 顶点个数
int **vertex;   // 顶点集合
int *vertex_neightbourNum;
int *best_sol; // 最优解
int *vertex_weight;

void init();
void print_best_weight();
inline int compare_without_weight(int s1, int c1, int s2, int c2);
inline int compare_with_weight(int s1, int c1, int w1, int s2, int c2, int w2);
void init_best();
void add(int c);
void remove(int c);
int in_tabu(int i);
int find_best_in_c(int allowTabu);
void uncov_r_weight_inc();
void localsearch(int maxStep);
int cost_C();
int weight_C();
void update_best_sol();
int check();
void random_change_cs_state(Vertex_information *cs, int vertex_num);
void change_cs_score_cost(Vertex_information *cs, float change_parameter);
int total_check();

void free_all()
{
    free(vertex);
    free(vertex_neightbourNum);
    free(best_sol);
    free(vertex_weight);
}

void build_instance_DIMACS(char *file)
{
    char line[1024];
    char tempstr1[10];
    FILE *fp;
    char *tempstr;
    int temp;
    int temp1;
    int temp2;
    int i, j, h, t;
    int **k;
    int *k_index;
    int lit;
    char p;
    char edge[5];
    int edge_num;

    fp = fopen(file, "r");
    tempstr = fgets(line, 100, fp);
    sscanf(line, "%c %s %d %d", &p, edge, &vertex_num, &edge_num);
    // printf("vertex_num=%d\n",vertex_num);//exit(0);
    vertex = (int **)malloc(vertex_num * vertex_num * sizeof(int)); // 顶点集合
    vertex_neightbourNum = (int *)malloc(vertex_num * sizeof(int)); // 顶点邻居个数
    best_sol = (int *)malloc(vertex_num * sizeof(int));             // 最优解
    vertex_weight = (int *)malloc(vertex_num * sizeof(int));        // 动态权重
    // variable_cover=(int *)malloc(vertex_num*sizeof(int));
    k_index = (int *)malloc(vertex_num * sizeof(int));
    k = (int **)malloc(vertex_num * vertex_num * sizeof(int));
    srand((unsigned)time(NULL)); // 初始化随即种子
    for (j = 0; j < vertex_num; j++)
    {
        // temp = fscanf(fp, "%d", &cs[j].cost);
        // temp = fscanf(fp, "%d", &cs[j].cost);
        cs[j].cost = 1;
        cs[j].config = 1;
        //     cs[j].cschange=1;
        cs[j].time_stamp = 1;
        cs[j].is_in_c = 0;
        cs[j].num_in_c = 0;
        // cs[j].must_in_c=0;
        cs[j].num_in_c = 0;
        cs[j].must_in_c = 0;
        cs[j].weight = (j + 1) % 200 + 1; // 生成权重
        vertex_neightbourNum[j] = 0;
        best_sol[j] = 0;
        vertex_weight[j] = 0;
        // variable_cover[j]=0;
        k[j] = (int *)malloc(vertex_num * sizeof(int));
        //     printf("cs[%d].cost=%d\n",j,cs[j].cost);
    }

    int ii;
    for (ii = 0; ii < vertex_num; ii++)
        k_index[ii] = 0;
    for (ii = 0; ii < edge_num; ii++)
    {
        tempstr = fgets(line, 100, fp);
        // cout<<line<<endl;
        sscanf(line, "%c %d %d", &e, &i, &j);

        k[i - 1][k_index[i - 1]] = j - 1;
        k_index[i - 1]++;

        k[j - 1][k_index[j - 1]] = i - 1;
        k_index[j - 1]++;
        // cout<<"aa"<<endl;
    }
    // cout<<"sb"<<endl;
    for (i = 0; i < vertex_num; i++)
    {
        if (k_index[i] == 0)
            printf("Neighbour wrong\n");
        vertex_neightbourNum[i] = k_index[i];
        vertex[i] = (int *)malloc(vertex_neightbourNum[i] * sizeof(int));
        for (j = 0; j < vertex_neightbourNum[i]; j++)
            vertex[i][j] = k[i][j];
        vertex_weight[i] = 1;
        cs[i].score = vertex_neightbourNum[i] + 1; // 自身也要算+1
    }

    free(k);
    fclose(fp);
    int min_cover = INT_MAX, max_cover = 0;
    int avg_cover, sum = 0;
    for (i = 0; i < vertex_num; i++)
    {
        if (min_cover > vertex_neightbourNum[i])
            min_cover = vertex_neightbourNum[i];
        if (max_cover < vertex_neightbourNum[i])
            max_cover = vertex_neightbourNum[i];
        sum += vertex_neightbourNum[i];
    }
    avg_cover = sum / (2 * vertex_num);

    for (i = 0; i < vertex_num; i++)
    {
        if (vertex_neightbourNum[i] == 1)
        {
            // cs[i].must_not_in_c=1;
            cs[vertex[i][0]].must_in_c = 1;
            // printf("must not = %d  must = %d\n",i,vertex[i][0]);
        }
    }
    // printf("vertex_neightbourNum:\n");
    // for (int i = 0; i < vertex_num; i++)
    // {
    //     printf("Vertex %d has %d neighbors\n", i, vertex_neightbourNum[i]);
    // }

    // // 打印 vertex_weight 数组
    // printf("vertex_weight:\n");
    // for (int i = 0; i < vertex_num; i++)
    // {
    //     printf("Vertex %d has weight %d\n", i, vertex_weight[i]);
    // }

    // // 打印 vertex[i] 数组（邻接顶点）
    // printf("vertex (adjacency lists):\n");
    // for (int i = 0; i < vertex_num; i++)
    // {
    //     printf("Vertex %d has neighbors: ", i);
    //     for (int j = 0; j < vertex_neightbourNum[i]; j++)
    //     {
    //         printf("%d ", vertex[i][j]);
    //     }
    //     printf("\n");
    // }
    // for (int i = 0; i < vertex_num; i++)
    // {
    //     printf("Vertex %d has cs.weight = %d\n", i, cs[i].weight);
    // }
    // printf("vertex neighbournum:\n");
    // for (int i = 0; i < vertex_num; i++)
    // {
    //     printf("%d,", vertex_neightbourNum[i]);
    // }
    // printf("vertex\n");
    // for (int i = 0; i < vertex_num; i++)
    // {
    //     for (int j = 0; j < vertex_num; j++)
    //     {
    //         printf("%d,", vertex[i][j]);
    //     }
    // }
}

void build_instance(char *file)
{

    char line[1024];
    FILE *fp;
    char *tempstr;
    int temp;
    int i, j, h, t;
    int *k;
    int k_index;
    int lit;

    fp = fopen(file, "r");
    tempstr = fgets(line, 100, fp);
    tempstr = fgets(line, 100, fp);
    sscanf(line, "%d", &vertex_num);
    //   printf("vertex_num=%d\n",vertex_num);
    vertex = (int **)malloc(vertex_num * vertex_num * sizeof(int)); // 顶点集合
    vertex_neightbourNum = (int *)malloc(vertex_num * sizeof(int)); // 顶点邻居个数
    best_sol = (int *)malloc(vertex_num * sizeof(int));             // 最优解
    vertex_weight = (int *)malloc(vertex_num * sizeof(int));        // 动态权重
    // variable_cover=(int *)malloc(vertex_num*sizeof(int));
    k = (int *)malloc(vertex_num * sizeof(int));

    tempstr = fgets(line, 100, fp);
    while (line[0] != '*')
        tempstr = fgets(line, 100, fp);
    for (j = 0; j < vertex_num; j++)
    {
        temp = fscanf(fp, "%d", &cs[j].cost);
        cs[j].cost = 1;
        cs[j].config = 1;
        //     cs[j].cschange=1;
        cs[j].time_stamp = 1;
        cs[j].is_in_c = 0;
        cs[j].num_in_c = 0;
        cs[j].must_in_c = 0;
        cs[j].must_not_in_c = 0;
        // cs[j].weight = (j + 1) % 200 + 1;
        vertex_neightbourNum[j] = 0;
        best_sol[j] = 0;
        vertex_weight[j] = 0;
        // variable_cover[j]=0;
    }
    tempstr = fgets(line, 100, fp);
    while (line[0] != '*')
        tempstr = fgets(line, 100, fp);

    for (i = 0; i < vertex_num; i++)
    {
        k_index = 0;
        for (j = 0; j < vertex_num; j++)
        {
            temp = fscanf(fp, "%d", &lit);
            if (i == j)
                continue;
            if (lit == 1)
            {
                k[k_index] = j;
                k_index++;
            } // k_index表示每个点的度数
        }
        if (k_index == 0)
        {
            printf("Neighbour wrong\n");
            exit(0);
        }
        vertex_neightbourNum[i] = k_index;
        vertex[i] = (int *)malloc(vertex_neightbourNum[i] * sizeof(int));
        for (j = 0; j < vertex_neightbourNum[i]; j++)
            vertex[i][j] = k[j];
        vertex_weight[i] = 1;
        cs[i].score = vertex_neightbourNum[i] + 1; // 自身也要算+1
        // printf("cs[%d].score = %d\n",i,cs[i].score);
    }
    free(k);
    fclose(fp);

    // 重新打开文件并跳到权重部分
    fp = fopen(file, "r");
    if (fp == NULL)
    {
        perror("Error opening file");
        exit(EXIT_FAILURE);
    }

    // 跳过顶点数量、Positions 和连接矩阵部分
    for (i = 0; i < 2 + vertex_num; i++)
    {
        if (fgets(line, sizeof(line), fp) == NULL)
        {
            fprintf(stderr, "Error: Failed to read line %d.\n", i);
            fclose(fp);
            exit(EXIT_FAILURE);
        }
        //printf("Skipping line: %s", line);
    }
    while (fgets(line, sizeof(line), fp) != NULL && strstr(line, "WEIGHTS") == NULL)
    {
        //printf("Skipping line: %s", line);
    }
    //printf("Reached WEIGHTS section.\n");

    // 读取权重部分
    for (i = 0; i < vertex_num; i++)
    {
        if (fscanf(fp, "%d", &cs[i].weight) != 1)
        { // 直接使用 fscanf
            fprintf(stderr, "Error: Invalid vertex weight data at vertex %d.\n", i);
            fclose(fp);
            exit(EXIT_FAILURE);
        }
        //printf("Vertex %d has weight %d\n", i, cs[i].weight);
    }

    int min_cover = INT_MAX, max_cover = 0;
    int avg_cover, sum = 0;
    for (i = 0; i < vertex_num; i++)
    {
        if (min_cover > vertex_neightbourNum[i])
            min_cover = vertex_neightbourNum[i];
        if (max_cover < vertex_neightbourNum[i])
            max_cover = vertex_neightbourNum[i];
        sum += vertex_neightbourNum[i];
    }
    avg_cover = sum / (2 * vertex_num);

    // printf("度为1的顶点\n");
    for (i = 0; i < vertex_num; i++)
    {

        if (vertex_neightbourNum[i] == 1)
        {
            // cs[i].must_not_in_c=1;
            cs[vertex[i][0]].must_in_c = 1;
            // printf("must not = %d  must = %d\n",i,vertex[i][0]);
        }

        /*if(vertex_neightbourNum[i]==2){
            for(j=0;j<2;j++){
                if(vertex_neightbourNum[vertex[i][0]]==1||vertex_neightbourNum[vertex[i][1]]==1){
                    if(vertex_neightbourNum[vertex[i][0]]!=1) cs[vertex[i][0]].must_in_c=1;
                    if(vertex_neightbourNum[vertex[i][1]]!=1) cs[vertex[i][1]].must_in_c=1;
                }
            }
        }*/
    }

    /*for(i=0;i<vertex_num;i++){
    if(cs[i].must_in_c==1){
        printf("must = %d\n", i);
    }
    }*/

    printf("\n");
    printf("cs[i].weight (weights of each vertex from cs[]):\n");
    for (int i = 0; i < vertex_num; i++)
    {
        printf("Vertex %d has cs.weight = %d\n", i, cs[i].weight);
    }
}

void build_instance_UDG(char *file)
{
    char line[1024];
    FILE *fp;
    int i, j;
    int **k;      // 临时二维数组存储邻接信息
    int *k_index; // 每个顶点的邻居计数器

    // 打开文件
    fp = fopen(file, "r");
    if (fp == NULL)
    {
        perror("Error opening file");
        exit(EXIT_FAILURE);
    }

    // 读取第一行：顶点数量
    if (fgets(line, sizeof(line), fp) == NULL)
    {
        fprintf(stderr, "Error: Failed to read the first line of the file.\n");
        fclose(fp);
        exit(EXIT_FAILURE);
    }
    sscanf(line, "%d", &vertex_num);
    printf("vertex_num = %d\n", vertex_num);

    // 分配内存
    vertex = (int **)malloc(vertex_num * sizeof(int *));
    vertex_neightbourNum = (int *)calloc(vertex_num, sizeof(int));
    best_sol = (int *)calloc(vertex_num, sizeof(int));
    vertex_weight = (int *)calloc(vertex_num, sizeof(int));
    k_index = (int *)calloc(vertex_num, sizeof(int));
    k = (int **)malloc(vertex_num * sizeof(int *));
    for (i = 0; i < vertex_num; i++)
    {
        k[i] = (int *)malloc(vertex_num * sizeof(int));
    }
    // 跳过权重部分
    // for (i = 0; i < vertex_num; i++)
    // {
    //     if (fgets(line, sizeof(line), fp) == NULL)
    //     {
    //         fprintf(stderr, "Error: Failed to skip vertex weights.\n");
    //         fclose(fp);
    //         exit(EXIT_FAILURE);
    //     }
    // }

    // 读取权重部分
    for (i = 0; i < vertex_num; i++)
    {
        if (fscanf(fp, "%d %d", &j, &vertex_weight[i]) != 2)
        {
            fprintf(stderr, "Error: Invalid vertex weight data at vertex %d.\n", i);
            fclose(fp);
            exit(EXIT_FAILURE);
        }
        if (j != i)
        {
            fprintf(stderr, "Error: Vertex order mismatch at vertex %d.\n", i);
            fclose(fp);
            exit(EXIT_FAILURE);
        }
        cs[i].weight = vertex_weight[i]; // 存储权重到 cs[i].weight
    }

    for (j = 0; j < vertex_num; j++)
    {
        cs[j].cost = 1;
        cs[j].config = 1;
        //     cs[j].cschange=1;
        cs[j].time_stamp = 1;
        cs[j].is_in_c = 0;
        cs[j].num_in_c = 0;
        // cs[j].must_in_c=0;
        cs[j].num_in_c = 0;
        cs[j].must_in_c = 0;
        // cs[j].weight=(j+1)%200+1;
        vertex_neightbourNum[j] = 0;
        best_sol[j] = 0;
        vertex_weight[j] = 0;
        // variable_cover[j]=0;
    }

    // 跳过空行
    if (fgets(line, sizeof(line), fp) == NULL || line[0] != '\n')
    {
        fprintf(stderr, "Error: Missing or invalid blank line after vertex weights.\n");
        fclose(fp);
        exit(EXIT_FAILURE);
    }

    // 读取边信息
    while (fscanf(fp, "%d %d", &i, &j) == 2)
    {
        if (i >= vertex_num || j >= vertex_num || i < 0 || j < 0)
        {
            fprintf(stderr, "Invalid edge (%d, %d) ignored.\n", i, j);
            continue;
        }

        // 添加边 (i -> j)
        int duplicate = 0;
        for (int temp = 0; temp < k_index[i]; temp++)
        {
            if (k[i][temp] == j)
            {
                duplicate = 1;
                break;
            }
        }
        if (!duplicate)
        {
            k[i][k_index[i]++] = j;
        }

        // 添加边 (j -> i)
        duplicate = 0;
        for (int temp = 0; temp < k_index[j]; temp++)
        {
            if (k[j][temp] == i)
            {
                duplicate = 1;
                break;
            }
        }
        if (!duplicate)
        {
            k[j][k_index[j]++] = i;
        }
    }

    fclose(fp);

    // 转移邻接信息到最终的 vertex 数组
    for (i = 0; i < vertex_num; i++)
    {
        vertex[i] = (int *)malloc(k_index[i] * sizeof(int));
        vertex_neightbourNum[i] = k_index[i];
        for (j = 0; j < k_index[i]; j++)
        {
            vertex[i][j] = k[i][j];
        }
        vertex_weight[i] = 1;
        cs[i].score = vertex_neightbourNum[i] + 1;
    }

    // 释放临时数组
    for (i = 0; i < vertex_num; i++)
    {
        free(k[i]);
    }
    free(k);
    free(k_index);

    int min_cover = INT_MAX, max_cover = 0;
    int avg_cover, sum = 0;
    for (i = 0; i < vertex_num; i++)
    {
        if (min_cover > vertex_neightbourNum[i])
            min_cover = vertex_neightbourNum[i];
        if (max_cover < vertex_neightbourNum[i])
            max_cover = vertex_neightbourNum[i];
        sum += vertex_neightbourNum[i];
    }
    avg_cover = sum / (2 * vertex_num);

    for (i = 0; i < vertex_num; i++)
    {
        if (vertex_neightbourNum[i] == 1)
        {
            // cs[i].must_not_in_c=1;
            cs[vertex[i][0]].must_in_c = 1;
            // printf("must not = %d  must = %d\n",i,vertex[i][0]);
        }
    }

    // // 输出统计信息
    // printf("Graph loaded successfully with %d vertices and edges read from the file.\n", vertex_num);
    // // 打印 vertex_weight 数组
    // printf("vertex_weight:\n");
    // for (int i = 0; i < vertex_num; i++)
    // {
    //     printf("Vertex %d has weight %d\n", i, vertex_weight[i]);
    // }

    // // 打印 vertex[i] 数组（邻接顶点）
    // printf("vertex (adjacency lists):\n");
    // for (int i = 0; i < vertex_num; i++)
    // {
    //     printf("Vertex %d has neighbors: ", i);
    //     for (int j = 0; j < vertex_neightbourNum[i]; j++)
    //     {
    //         printf("%d ", vertex[i][j]);
    //     }
    //     printf("\n");
    // }
    printf("cs[i].weight (weights of each vertex from cs[]):\n");
    for (int i = 0; i < vertex_num; i++)
    {
        printf("Vertex %d has cs.weight = %d\n", i, cs[i].weight);
    }
}

void trim_whitespace(char *str)
{
    char *end;

    // 去除前导空格
    while (isspace((unsigned char)*str))
    {
        str++;
    }

    if (*str == '\0')
    {
        return; // 字符串全是空格
    }

    // 去除尾部空格
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end))
    {
        end--;
    }

    // 设置新的字符串终止符
    *(end + 1) = '\0';
}

// 构建图实例


void build_instance_ins(char *file)
{
    char line[1024];
    char tempstr1[10];
    FILE *fp;
    char *tempstr;
    int temp;
    int temp1;
    int temp2;
    int i, j, h, t;
    int **k;
    int *k_index;
    int lit;
    char p;
    char edge[5];
    int edge_num;
    double w;

    fp = fopen(file, "r");
    // tempstr=fgets(line, 100, fp);
    tempstr = fgets(line, 100, fp);
    sscanf(line, "%d"
                 "%d",
           &vertex_num, &edge_num);
    // cout<<"ab"<<endl;
    printf("vertex_num=%d edge_num=%d \n", vertex_num, edge_num);   // exit(0);
    vertex = (int **)malloc(vertex_num * vertex_num * sizeof(int)); // 顶点集合
    vertex_neightbourNum = (int *)malloc(vertex_num * sizeof(int)); // 顶点邻居个数
    best_sol = (int *)malloc(vertex_num * sizeof(int));             // 最优解
    vertex_weight = (int *)malloc(vertex_num * sizeof(int));        // 动态权重
    // variable_cover=(int *)malloc(vertex_num*sizeof(int));
    k_index = (int *)malloc(vertex_num * sizeof(int));
    k = (int **)malloc(vertex_num * vertex_num * sizeof(int));
    for (j = 0; j < vertex_num; j++)
    {
        cs[j].cost = 1;
        cs[j].config = 1;
        //     cs[j].cschange=1;
        cs[j].time_stamp = 1;
        cs[j].is_in_c = 0;
        cs[j].num_in_c = 0;
        // cs[j].must_in_c=0;
        vertex_neightbourNum[j] = 0;
        best_sol[j] = 0;
        vertex_weight[j] = 0;
        // variable_cover[j]=0;
        k[j] = (int *)malloc(vertex_num * sizeof(int));
        //     printf("cs[%d].cost=%d\n",j,cs[j].cost);
    }

    int ii;
    for (ii = 0; ii < vertex_num; ii++)
        k_index[ii] = 0;
    for (ii = 0; ii < edge_num; ii++)
    {
        tempstr = fgets(line, 100, fp);
        // cout<<line<<endl;
        sscanf(line, "%d %d %lf", &i, &j, &w);

        k[i][k_index[i]] = j;
        k_index[i]++;

        k[j][k_index[j]] = i;
        k_index[j]++;
        // cout<<"aa"<<endl;
    }
    for (i = 0; i < vertex_num; i++)
    {
        if (k_index[i] == 0)
            printf("Neighbour wrong\n");
        vertex_neightbourNum[i] = k_index[i];
        vertex[i] = (int *)malloc(vertex_neightbourNum[i] * sizeof(int));
        for (j = 0; j < vertex_neightbourNum[i]; j++)
            vertex[i][j] = k[i][j];
        vertex_weight[i] = 1;
        cs[i].score = vertex_neightbourNum[i] + 1; // 自身也要算+1
    }

    free(k);
    fclose(fp);
    int min_cover = INT_MAX, max_cover = 0;
    int avg_cover, sum = 0;
    for (i = 0; i < vertex_num; i++)
    {
        if (min_cover > vertex_neightbourNum[i])
            min_cover = vertex_neightbourNum[i];
        if (max_cover < vertex_neightbourNum[i])
            max_cover = vertex_neightbourNum[i];
        sum += vertex_neightbourNum[i];
    }
    avg_cover = sum / (2 * vertex_num);
}

void pruning()
{
    int i, j, k;
    int hh;
    int s;
    int flag;
    k = cost_C();
    for (i = 0; i < vertex_num; i++)
    {
        s = 0;
        flag = 0;
        if (cs[i].is_in_c == 1 && cs[i].num_in_c == 2)
        {
            for (j = 0; j < vertex_neightbourNum[i]; j++)
            {
                hh = vertex[i][j];
                if (cs[hh].num_in_c >= 2 && cs[hh].is_in_c == 0)
                    s++;
                if (cs[hh].num_in_c >= 3 && cs[hh].is_in_c == 1)
                {
                    flag = 1;
                }
            }
            if (s == vertex_neightbourNum[i] - 1 && flag == 1)
            {
                remove(i);
            }
        }
    }
}
