#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "measurement.h" // 复用 Day 1 的工具

#define N_TESTS 100000 

// ----------------------------------------------------------------
// [核心防御代码] 恒定时间选择函数
// ----------------------------------------------------------------
// 功能：等同于 return choice ? a : b;
// 要求：choice 必须是 0 或 1
uint64_t constant_time_select(uint64_t a, uint64_t b, uint64_t choice) {
    // 1. 生成掩码
    // 如果 choice=1, mask=0xFF...FF
    // 如果 choice=0, mask=0x00...00
    uint64_t mask = -(int64_t)choice;
    
    // 2. 位运算选择
    // 无论 choice 是什么，这里都执行了相同数量的 AND, NOT, OR 操作
    return (mask & a) | (~mask & b);
}

// ----------------------------------------------------------------
// [对比组] 不安全的选择函数
// ----------------------------------------------------------------
uint64_t insecure_select(uint64_t a, uint64_t b, uint64_t choice) {
    // 典型的分支逻辑，会被编译器编译成条件跳转指令 (JZ/JNZ)
    if (choice) {
        return a;
    } else {
        return b;
    }
}

// ----------------------------------------------------------------
// 统计与测试框架 (简化版 Day 3)
// ----------------------------------------------------------------
typedef struct { double mean; double m2; long count; } t_ctx;

void update_stats(t_ctx *ctx, double val) {
    ctx->count++;
    double delta = val - ctx->mean;
    ctx->mean += delta / ctx->count;
    ctx->m2 += delta * (val - ctx->mean);
}

double calc_t_value(t_ctx *ctx0, t_ctx *ctx1) {
    if (ctx0->count < 2 || ctx1->count < 2) return 0.0;
    double var0 = ctx0->m2 / (ctx0->count - 1);
    double var1 = ctx1->m2 / (ctx1->count - 1);
    return (ctx0->mean - ctx1->mean) / sqrt(var0/ctx0->count + var1/ctx1->count);
}

// ----------------------------------------------------------------
// 主函数
// ----------------------------------------------------------------
int main() {
    srand(time(NULL));
    uint64_t start, end, cycles;
    t_ctx t0_insecure, t1_insecure; // 不安全组的统计
    t_ctx t0_secure, t1_secure;     // 安全组的统计
    
    // 初始化统计结构
    t0_insecure = (t_ctx){0}; t1_insecure = (t_ctx){0};
    t0_secure = (t_ctx){0};   t1_secure = (t_ctx){0};

    printf("[Day 4] 恒定时间编程防御验证...\n");
    printf("目标：比较 if-else 与 位掩码(Masking) 的侧信道特征\n\n");

    uint64_t val_a = 0xAAAAAAAA;
    uint64_t val_b = 0xBBBBBBBB;
    volatile uint64_t result; // 防止优化

    for (int i = 0; i < N_TESTS; i++) {
        uint64_t choice = rand() % 2; // 0 或 1 (模拟 Key 的一位)
        
        // --- 1. 测试不安全函数 ---
        start = rdtsc();
        result = insecure_select(val_a, val_b, choice);
        end = rdtsc();
        cycles = end - start;
        
        if (choice) update_stats(&t1_insecure, (double)cycles);
        else        update_stats(&t0_insecure, (double)cycles);

        // --- 2. 测试安全函数 ---
        start = rdtsc();
        result = constant_time_select(val_a, val_b, choice);
        end = rdtsc();
        cycles = end - start;

        if (choice) update_stats(&t1_secure, (double)cycles);
        else        update_stats(&t0_secure, (double)cycles);
    }

    printf("运行完成 (%d 次采样)。结果如下：\n", N_TESTS);
    printf("--------------------------------------------------\n");
    
    double t_bad = calc_t_value(&t0_insecure, &t1_insecure);
    printf("[不安全实现] if-else\n");
    printf("  -> T-value: %.2f  [%s]\n", t_bad, fabs(t_bad) > 4.5 ? "FAIL: 泄露!" : "PASS: 安全");

    double t_good = calc_t_value(&t0_secure, &t1_secure);
    printf("[安全实现]   Bitmask\n");
    printf("  -> T-value: %.2f  [%s]\n", t_good, fabs(t_good) > 4.5 ? "FAIL: 泄露!" : "PASS: 安全");
    printf("--------------------------------------------------\n");

    return 0;
}