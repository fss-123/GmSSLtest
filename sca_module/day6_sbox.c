#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

// 模拟一个 256 字节的 S-Box
// 实际上里面的值是什么不重要，重要的是我们访问了哪个下标
uint8_t SBox[256];

void init_sbox() {
    for (int i = 0; i < 256; i++) {
        SBox[i] = (uint8_t)(i ^ 0x55); // 随便填点数据
    }
}

// ----------------------------------------------------------------
// [场景 1] 固定模式：总是访问同一个位置
// 模拟：攻击者试图让 Cache 进入特定状态
// ----------------------------------------------------------------
void access_fixed() {
    volatile uint8_t val;
    int index = 0; // 总是访问 SBox[0]
    
    // 访问 10000 次
    for (int i = 0; i < 10000; i++) {
        val = SBox[index]; 
    }
}

// ----------------------------------------------------------------
// [场景 2] 随机模式：访问不同位置
// 模拟：加密随机明文，导致 Cache 抖动
// ----------------------------------------------------------------
void access_random() {
    volatile uint8_t val;
    int index;
    
    // 访问 10000 次
    for (int i = 0; i < 10000; i++) {
        index = rand() % 256; // 随机下标
        val = SBox[index];
    }
}

int main(int argc, char *argv[]) {
    init_sbox();
    srand(time(NULL));

    if (argc < 2) {
        printf("Usage: %s [mode]\n", argv[0]);
        printf("  0: Fixed Access (Low Cache Miss)\n");
        printf("  1: Random Access (High Cache Miss)\n");
        return 1;
    }

    int mode = atoi(argv[1]);

    if (mode == 0) {
        printf("Running FIXED access pattern...\n");
        access_fixed();
    } else {
        printf("Running RANDOM access pattern...\n");
        access_random();
    }

    return 0;
}