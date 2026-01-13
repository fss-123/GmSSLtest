# 🔐 Side-Channel Attack & Defense Lab (侧信道攻击与防护实验)

> **本项目记录了从零构建侧信道攻击（SCA）测试环境、验证计时泄漏、到实现恒定时间（Constant-Time）防御算法的完整学习路径。**

## 📂 项目背景
本项目属于密码工程（Crypto Engineering）的进阶学习，旨在验证“数学上安全的算法在物理实现上可能存在漏洞”。
通过使用 CPU 时间戳计数器（RDTSC）和统计学工具（T-test），模拟并检测了针对分支逻辑和内存访问的侧信道攻击。

**环境依赖：**
* **OS**: WSL (Ubuntu 22.04) / Linux
* **Compiler**: GCC (建议关闭优化 `-O0` 以观察原始逻辑)
* **Tools**: Valgrind (Cachegrind), Make
* **Architecture**: x86_64 (依赖 `rdtsc` 指令)

---

## 📅 学习路线与实验内容

### Day 1: 构建高精度测量尺 (The Measurement)
**目标**：在纳秒级精度下测量代码执行时间，确立实验环境的“底噪”。
* **核心技术**：内联汇编调用 x86 `rdtsc` 指令读取 CPU 周期。
* **实验结果**：测得空函数调用的固有开销（底噪）约为 **20-40 Cycles**。
* **关键代码**：
    ```c
    static inline uint64_t rdtsc() {
        unsigned int lo, hi;
        __asm__ volatile ("rdtsc" : "=a" (lo), "=d" (hi));
        return ((uint64_t)hi << 32) | lo;
    }
    ```

### Day 2: 逻辑分支的计时泄漏 (Timing Leakage)
**目标**：验证 `if (key)` 语句会导致可观测的时间差异。
* **原理**：CPU 分支预测和不同执行路径导致指令周期数不同。
* **实验**：编写依赖密钥的分支代码（不安全实现）。
* **发现**：`Key=0` (Fast Path) 与 `Key=1` (Slow Path) 存在肉眼可见的周期差（e.g., 50 vs 2000 cycles）。

### Day 3: 统计学显微镜 (Statistical Analysis)
**目标**：在系统噪声下检测微小的计时泄漏。
* **核心技术**：**Welch's T-test** (韦尔奇T检验)。
* **实现**：实现了在线 Welford 算法计算均值和方差，无需存储海量数据。
* **判定标准**：
    * `|T-value| > 4.5`: **FAIL** (存在显著泄漏，99.999% 确信)
    * `|T-value| < 4.5`: **PASS** (在统计学上无法区分，视为安全)

### Day 4: 恒定时间编程防御 (Constant-Time Programming)
**目标**：消除分支，实现“与数据无关”的执行流。
* **核心防御**：**位掩码 (Bitmasking)**。
* **逻辑转换**：
    * 不安全：`if (choice) return a; else return b;`
    * 安全：`mask = -choice; return (mask & a) | (~mask & b);`
* **结果**：安全实现的 T-value 降低至 0 附近，成功消除计时泄漏。

### Day 5: 工业级大数防御 (OpenSSL Case Study)
**目标**：复现 OpenSSL 中的 `BN_consttime_swap` 算法。
* **场景**：RSA/ECC 中的大整数条件交换。
* **技术**：基于 XOR 的无分支交换。
    ```c
    // 无论 condition 是 0 还是 1，执行的指令和访存完全一致
    t = a ^ b;
    t &= mask;
    a ^= t; b ^= t;
    ```
* **验证**：对比了 `if-swap` 和 `xor-swap` 的 T-test 数据，后者表现完美。

### Day 6: 缓存侧信道 (Cache Side-Channel)
**目标**：透视 CPU 缓存行为，验证 S-Box 查表的风险。
* **工具**：`valgrind --tool=cachegrind`
* **对比模式**：
    1.  **Fixed Access**: 模拟攻击者固定访问，Cache 命中率高，Miss Rate 极低。
    2.  **Random Access**: 模拟正常加密，导致 Cache 抖动，**L1 Miss Rate 显著升高**。
* **结论**：S-Box 查表 (`out = Sbox[key]`) 会泄露密钥对内存的访问模式，应使用 **Bitslicing** (比特切片) 技术替代。

### Day 7: 风险评估与总结 (Audit & Report)
**产出**：完成了一份针对自研密码算法的侧信道风险评估报告。
* **核心审计点**：
    1.  ❌ 禁止依赖密钥的条件分支 (`if (secret)`)。
    2.  ❌ 禁止依赖密钥的内存访问 (`Array[secret]`)。
    3.  ✅ 必须通过 T-test (`dudect` 逻辑) 验证。

---

## 🛠️ 目录结构

```text
sca_module/
├── measurement.h        # [Core] RDTSC 计时工具与空函数基准
├── day1_calibration.c   # 环境底噪校准
├── day2_branch.c        # 分支计时泄漏演示
├── day3_ttest.c         # T-test 统计检测器 (含 Welford 算法)
├── day4_constant_time.c # 位掩码防御 vs 不安全实现对比
├── day5_bn_swap.c       # OpenSSL 大数恒定时间交换模拟
└── day6_s