#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "measurement.h" // 复用 Day 1 的工具

#define N 100   // 测量次数
#define DELAY_LOOP 500 // 分支内的循环次数，模拟复杂运算

// ----------------------------------------------------------------
// 受害者函数 (Victim Function)
// 这是一个典型的"不安全"实现。
// 它根据 key 的最低位是否为 1，决定是否执行一段耗时操作。
// ----------------------------------------------------------------
void vulnerable_function(uint8_t key) {
    // 检查 key 的最后一位 (key & 1)
    if (key & 1) {
        // 如果是 1，执行额外操作 (模拟 RSA 中的模乘或 AES 中的查表)
        // 使用 volatile 防止编译器发现这循环没意义把它优化掉
        for (volatile int i = 0; i < DELAY_LOOP; i++);
    } 
    // 如果是 0，什么都不做，直接通过
}

int main() {
    uint64_t t1, t2;
    uint64_t cycles;
    
    printf("[Day 2] 正在分析分支依赖的时间差异...\n");
    printf("Key | Duration (Cycles) | Inference\n");
    printf("----|-------------------|----------\n");

    // 我们交替测试 Key = 0 和 Key = 1
    for (int i = 0; i < 10; i++) {
        // 构造测试密钥：偶数为0，奇数为1
        uint8_t test_key = i % 2; 
        
        // 1. 测量开始
        t1 = rdtsc();
        
        // 2. 执行受害者函数
        vulnerable_function(test_key);
        
        // 3. 测量结束
        t2 = rdtsc();
        
        cycles = t2 - t1;

        // 简单的打印分析
        printf(" %d  | %lu \t\t| %s\n", 
            test_key, 
            cycles,
            (cycles > 1000) ? "Slow (Path B)" : "Fast (Path A)" 
        );
    }

    return 0;
}