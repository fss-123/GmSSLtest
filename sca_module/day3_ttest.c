#include <stdio.h>
#include <stdint.h>
#include <math.h> // 需要数学库计算 sqrt
#include <stdlib.h>
#include <time.h>
#include "measurement.h"

#define N_TESTS 100000 // 我们跑 10 万次！

// ----------------------------------------------------------------
// 统计结构体 (用于在线计算均值和方差)
// ----------------------------------------------------------------
typedef struct {
    double mean;
    double m2; // 用于计算方差的辅助变量
    long count;
} t_ctx;

// 初始化
void init_stats(t_ctx *ctx) {
    ctx->mean = 0;
    ctx->m2 = 0;
    ctx->count = 0;
}

// 更新统计数据 (Welford算法)
void update_stats(t_ctx *ctx, double val) {
    ctx->count++;
    double delta = val - ctx->mean;
    ctx->mean += delta / ctx->count;
    double delta2 = val - ctx->mean;
    ctx->m2 += delta * delta2;
}

// 计算 t-value
double calc_t_value(t_ctx *ctx0, t_ctx *ctx1) {
    double var0 = ctx0->m2 / (ctx0->count - 1);
    double var1 = ctx1->m2 / (ctx1->count - 1);
    double num = ctx0->mean - ctx1->mean;
    double den = sqrt(var0 / ctx0->count + var1 / ctx1->count);
    return num / den;
}

// ----------------------------------------------------------------
// 被测函数区
// ----------------------------------------------------------------

// [函数1] 明显泄露的函数 (Day 2 的逻辑)
void leaky_function(uint8_t key) {
    if (key & 1) {
        for (volatile int i = 0; i < 50; i++); // 稍微减小一点延迟，增加难度
    }
}

// [函数2] 安全的函数 (空操作或恒定操作)
void safe_function(uint8_t key) {
    // 无论 key 是什么，做的操作都一样
    for (volatile int i = 0; i < 50; i++); 
    __asm__ volatile ("");
}

// ----------------------------------------------------------------
// 主流程
// ----------------------------------------------------------------
int main() {
    t_ctx t0, t1; // t0记录 key=0 的组，t1记录 key=1 的组
    uint64_t start, end, cycles;
    srand(time(NULL));

    printf("[Day 3] 统计分析检测器启动...\n");
    printf("运行次数: %d\n", N_TESTS);
    printf("阈值标准: |t-value| > 4.5 视为存在侧信道泄露\n\n");

    // --- 测试 1: Leaky Function ---
    init_stats(&t0);
    init_stats(&t1);
    
    printf("[*] 正在测试 Leaky Function ... ");
    fflush(stdout);

    for (int i = 0; i < N_TESTS; i++) {
        // 随机生成 key
        uint8_t key = rand() % 256;
        
        start = rdtsc();
        leaky_function(key);
        end = rdtsc();
        cycles = end - start;

        // 根据假设的分组条件 (key最后一位是0还是1) 分类更新统计数据
        if (key & 1) {
            update_stats(&t1, (double)cycles);
        } else {
            update_stats(&t0, (double)cycles);
        }
    }

    double t_leaky = calc_t_value(&t0, &t1);
    printf("完成!\n");
    printf("    -> T-value: %.2f  [%s]\n\n", 
        t_leaky, 
        fabs(t_leaky) > 4.5 ? "FAIL: 发现泄露!" : "PASS: 安全"
    );

    // --- 测试 2: Safe Function ---
    init_stats(&t0);
    init_stats(&t1);

    printf("[*] 正在测试 Safe Function ... ");
    fflush(stdout);

    for (int i = 0; i < N_TESTS; i++) {
        uint8_t key = rand() % 256;
        
        start = rdtsc();
        safe_function(key); // 换成安全函数
        end = rdtsc();
        cycles = end - start;

        if (key & 1) update_stats(&t1, (double)cycles);
        else update_stats(&t0, (double)cycles);
    }

    double t_safe = calc_t_value(&t0, &t1);
    printf("完成!\n");
    printf("    -> T-value: %.2f  [%s]\n", 
        t_safe, 
        fabs(t_safe) > 4.5 ? "FAIL: 发现泄露!" : "PASS: 安全"
    );

    return 0;
}