#include <stdio.h>
#include <stdint.h>
#include "measurement.h" 

#define N 1000 // 采样1000次，样本越多，越容易捕捉到纯净的最小值

int main() {
    uint64_t start, end;
    uint64_t cycles[N];
    uint64_t min = -1; // 初始化为最大整数
    uint64_t max = 0;
    uint64_t sum = 0;

    printf("[理论验证] 开始测量函数调用的固有开销（底噪）...\n");

    for (int i = 0; i < N; i++) {
        // 1. 记录起点
        start = rdtsc();
        
        // 2. 执行一个空操作
        // 理论上这应该消耗极少的时间，主要是“函数调用”和“返回”的指令开销
        empty_function();
        
        // 3. 记录终点
        end = rdtsc();

        // 4. 计算差值
        cycles[i] = end - start;
    }

    // 数据分析
    for (int i = 0; i < N; i++) {
        sum += cycles[i];
        if (cycles[i] < min) min = cycles[i];
        if (cycles[i] > max) max = cycles[i];
    }

    printf("--------------------------------\n");
    printf("平均开销 (Avg): %lu cycles (含有系统噪声)\n", sum / N);
    printf("最小开销 (Min): %lu cycles (最接近纯净的物理开销)\n", min);
    printf("最大开销 (Max): %lu cycles (遇到了上下文切换或中断)\n", max);
    printf("--------------------------------\n");

    // 让我们看看前5个数据，直观感受一下波动
    printf("样本采样 (前5次): ");
    for(int i=0; i<5; i++) printf("%lu ", cycles[i]);
    printf("\n");

    return 0;
}