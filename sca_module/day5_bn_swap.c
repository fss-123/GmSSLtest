#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "measurement.h" // 复用 Day 1 工具

#define N_TESTS 100000

// 模拟 RSA-2048，需要 32 个 64位整数 (32 * 64 = 2048 bits)
#define BN_WORDS 32 
typedef uint64_t BN_ULONG;

// ----------------------------------------------------------------
// [安全版] OpenSSL 风格的恒定时间交换
// ----------------------------------------------------------------
// 逻辑源自: openssl/crypto/bn/bn_const.c -> BN_consttime_swap
void bn_consttime_swap(BN_ULONG condition, BN_ULONG *a, BN_ULONG *b, int n) {
    // 1. 生成掩码: 0 -> 00...00, 1 -> FF...FF
    BN_ULONG swap_mask = -(int64_t)condition; 
    
    // 2. 逐字处理 (Word by Word)
    for (int i = 0; i < n; i++) {
        // 计算两数的差异
        BN_ULONG t = a[i] ^ b[i];
        
        // 如果 mask 是 0，则忽略差异(t=0)；如果 mask 是 1，则保留差异
        t &= swap_mask;
        
        // 应用差异
        a[i] ^= t;
        b[i] ^= t;
    }
}

// ----------------------------------------------------------------
// [不安全版] 普通的分支交换
// ----------------------------------------------------------------
void bn_insecure_swap(BN_ULONG condition, BN_ULONG *a, BN_ULONG *b, int n) {
    if (condition) {
        BN_ULONG tmp;
        for (int i = 0; i < n; i++) {
            tmp = a[i];
            a[i] = b[i];
            b[i] = tmp;
        }
    }
    // else: 什么都不做
}

// ----------------------------------------------------------------
// 统计框架 (T-test)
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
    // 初始化两个大数 A 和 B
    BN_ULONG bn_a[BN_WORDS];
    BN_ULONG bn_b[BN_WORDS];
    
    // 填充一些随机数据
    for(int i=0; i<BN_WORDS; i++) { bn_a[i] = 0xAAAAAAAAAAAAAAAA; bn_b[i] = 0x5555555555555555; }

    t_ctx t0_bad = {0}, t1_bad = {0};
    t_ctx t0_good = {0}, t1_good = {0};
    uint64_t start, end, cycles;

    printf("[Day 5] OpenSSL 大数恒定时间交换分析\n");
    printf("模拟对象: RSA-2048 (2048 bits / 32 words)\n\n");

    for (int i = 0; i < N_TESTS; i++) {
        BN_ULONG cond = rand() % 2; // Secret bit

        // --- 1. 测试不安全交换 ---
        // 重置数据以防覆盖后影响测试 (其实对于测时间不重要，但为了逻辑严谨)
        bn_a[0] = 0xAA; bn_b[0] = 0x55; 
        
        start = rdtsc();
        bn_insecure_swap(cond, bn_a, bn_b, BN_WORDS);
        end = rdtsc();
        cycles = end - start;

        if (cond) update_stats(&t1_bad, (double)cycles);
        else      update_stats(&t0_bad, (double)cycles);

        // --- 2. 测试安全交换 ---
        bn_a[0] = 0xAA; bn_b[0] = 0x55;

        start = rdtsc();
        bn_consttime_swap(cond, bn_a, bn_b, BN_WORDS);
        end = rdtsc();
        cycles = end - start;

        if (cond) update_stats(&t1_good, (double)cycles);
        else      update_stats(&t0_good, (double)cycles);
    }

    printf("结果分析 (T-value):\n");
    printf("--------------------------------------------------\n");
    
    double t_bad = calc_t_value(&t0_bad, &t1_bad);
    printf("[不安全] bn_insecure_swap (if-else)\n");
    printf("  -> T-value: %.2f  [%s]\n", t_bad, fabs(t_bad) > 4.5 ? "FAIL: 严重泄露" : "PASS");

    double t_good = calc_t_value(&t0_good, &t1_good);
    printf("[OpenSSL] bn_consttime_swap (XOR-Mask)\n");
    printf("  -> T-value: %.2f  [%s]\n", t_good, fabs(t_good) > 4.5 ? "FAIL" : "PASS: 安全");
    printf("--------------------------------------------------\n");

    return 0;
}