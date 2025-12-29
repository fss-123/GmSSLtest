# Week 5 - Day 4: 编写并加载第一个 OpenSSL Engine 插件

## 1. 实验目标
* **核心目的**：理解 OpenSSL/GmSSL 的 **Engine（引擎）机制**，学会如何在不修改核心源码的情况下，通过动态链接库（.so）扩展加密功能。
* **实验对象**：编写一个打印日志的“空壳”引擎，并将其注入到 GmSSL 运行时中。

## 2. 环境信息
* **系统**：WSL Ubuntu 22.04 LTS
* **GmSSL版本**：V2 (OpenSSL 1.1.1 架构分支)
* **核心库名称**：`libcrypto.so` (注意：不是 libgmssl)
* **工作目录**：`/root/gmssl-study/day4`

---

## 3. 详细操作步骤 (Step-by-Step)

### 第一步：准备工作
建立独立的实验目录，保持环境整洁。

* **执行命令**：
    ```bash
    cd ~/gmssl-study
    mkdir day4
    cd day4
    ```

### 第二步：编写引擎源码 (`my_engine.c`)
我们需要编写一个符合 OpenSSL Engine 接口规范的 C 语言程序。

* **关键代码逻辑**：
    1.  **`bind` 函数**：这是引擎的入口。当 GmSSL 加载它时，会调用此函数。
    2.  **`ENGINE_set_id/name`**：给引擎起个名字（ID: `myengine`）。
    3.  **`ENGINE_set_init_function`**：注册一个初始化函数，用于打印日志证明它活着。
    4.  **`IMPLEMENT_DYNAMIC_BIND_FN`**：宏定义，声明这是一个动态加载的引擎。

* **源码文件**：`my_engine.c` (代码内容见上文记录)

### 第三步：编译动态链接库 (Compile Shared Object)
将 C 代码编译成 `.so` 文件，使其能被动态加载。

* **执行命令**：
    ```bash
    gcc -fPIC -shared -o my_engine.so my_engine.c \
        -I /root/gmssl-study/install/include \
        -L /root/gmssl-study/install/lib \
        -lcrypto
    ```

* **参数详解（必考点）**：
    * `-fPIC`：Position Independent Code，**位置无关代码**。编译动态库必须加，保证代码可以在内存任意位置执行。
    * `-shared`：告诉编译器生成库文件（.so），而不是可执行程序。
    * `-I .../include`：指定头文件路径，否则编译器不认识 `ENGINE` 结构体。
    * **`-lcrypto`**：**关键修正点！** 链接核心加密库。在 GmSSL V2/OpenSSL 1.1.x 中，核心功能在 `libcrypto` 中，而非 `libgmssl`。

### 第三步：验证编译结果
确保 `.so` 文件生成成功。

* **执行命令**：
    ```bash
    ls -l my_engine.so
    ```
* **结果**：看到绿色的 `my_engine.so` 文件。

### 第四步：动态加载测试 (Load Engine)
使用 `gmssl` 命令行工具，通过 `dynamic` 接口强行加载我们的插件。

* **执行命令（注意顺序）**：
    ```bash
    /root/gmssl-study/install/bin/gmssl engine \
        -t -c -vvvv \
        -pre SO_PATH:/root/gmssl-study/day4/my_engine.so \
        -pre ID:myengine \
        -pre LIST_ADD:1 \
        -pre LOAD \
        dynamic
    ```

* **命令详解（避坑指南）**：
    * `-pre SO_PATH:...`：告诉 dynamic 引擎去哪里找我们的 `.so` 文件。
    * `-pre ID:myengine`：告诉它我们的引擎 ID 叫什么。
    * `-pre LOAD`：执行加载动作。
    * **`dynamic`**：**必须放在最后！** 这是目标引擎的名字。前面的 `-pre` 都是传给 `dynamic` 引擎的参数。如果把 `dynamic` 写在前面，参数就会失效，报错 `Cannot mix flags`。

---

## 4. 实验结果记录 (Evidence)

以下是成功加载引擎的运行截图。
可以看到 `[MyEngine] 引擎加载成功!` 和 `[MyEngine] 引擎正在初始化...` 的日志输出，证明代码已被成功注入。

day4/image.png

---

## 5. 实验总结 (Key Takeaways)
1.  **动态库机制**：掌握了 `-fPIC -shared` 编译动态库的方法，理解了 Linux 下 `.so` 文件的作用。
2.  **Engine 架构**：理解了 OpenSSL 的插件架构——主程序只负责定义接口（Interface），具体的算法实现可以通过 Engine 动态插入，实现了**解耦**。
3.  **命令行参数规则**：深刻体会了 OpenSSL 命令行工具中“参数必须在引擎名之前”的严格规则。