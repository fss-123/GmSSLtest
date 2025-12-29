# Week 5 - Day 2: GDB 动态调试 SSL 握手流程实战

## 1. 实验目标
* **核心目的**：透视 OpenSSL/GmSSL 的内部运行机制，验证 SSL 握手是由“状态机”驱动的。
* **使用的工具**：
    * `GmSSL` (命令行工具，充当客户端)
    * `GDB` (GNU Debugger，充当“显微镜”和“时间暂停器”)
* **实验对象**：连接百度 (`www.baidu.com:443`) 的标准 HTTPS 端口。

## 2. 环境信息
* **系统**：WSL Ubuntu 22.04 LTS
* **GmSSL版本**：V2 (OpenSSL 1.1.1 架构分支)
* **安装路径**：`/root/gmssl-study/install`
* **工作目录**：`/root/gmssl-study/day2`

---

## 3. 详细操作步骤 (Step-by-Step)

### 第一步：启动 GDB 并加载目标程序
我们需要告诉调试器 GDB，我们想运行什么程序，以及给它什么参数。

* **执行命令**：
    ```bash
    gdb --args /root/gmssl-study/install/bin/gmssl s_client -connect [www.baidu.com:443](https://www.baidu.com:443)
    ```
* **命令详解**：
    * `gdb`：启动调试器。
    * `--args`：这是一个关键参数。它告诉 GDB，“后面跟着的一长串，不仅仅是程序名，还包含了传给程序的参数”。
    * `/root/.../gmssl`：这是我们在 Day 1 编译出来的可执行文件（绝对路径）。
    * `s_client -connect ...`：这是 GmSSL 的内部命令，模拟一个浏览器向百度发起 SSL 连接。

### 第二步：设置断点 (Set Breakpoint)
为了看清握手细节，我们需要让程序在接收网络数据的那一瞬间停下来。

* **GDB 中输入**：
    ```gdb
    break ssl3_read_bytes
    ```
* **原理与现象**：
    * **原理**：`ssl3_read_bytes` 是 OpenSSL 底层负责读取网络字节的核心函数。
    * **现象**：GDB 会提示 `Make breakpoint pending on future shared library load? (y or n)`。
    * **为什么选 y？**：因为这个函数存在于 `libssl.so` 动态库中。程序刚启动时，库还没加载进内存，GDB 找不到这个名字。选 `y` 就是告诉 GDB：“等库加载进来了，立刻帮我拦住它！”

### 第三步：运行程序 (Run)
一切准备就绪，扣动扳机。

* **GDB 中输入**：
    ```gdb
    run
    ```
* **结果**：
    * 程序开始运行，尝试连接百度。
    * 当连接建立，百度服务器发回第一个数据包（ServerHello）时，程序会瞬间“冻结”在断点处。

### 第四步：查看函数调用栈 (Backtrace) —— **最核心的一步**
程序停住了，现在我们要用“X光”看看到底是谁在调用这一层底层的读取函数。

* **GDB 中输入**：
    ```gdb
    bt
    ```
* **解读堆栈信息**（从下往上）：
    1.  `main()`: 程序入口。
    2.  `s_client_main()`: 客户端主逻辑。
    3.  **`state_machine()` (关键!)**: 位于栈底上方。这证明了 SSL 握手完全是由一个**“状态机”**在控制流程（现在该读什么？下一步该发什么？）。
    4.  `tls_get_message_header()`: 状态机想去读一个消息头。
    5.  `ssl3_read_bytes()`: 最顶层（当前断点），正在干苦力，从网络中搬运字节。

---

## 4. 实验结果记录 (Evidence)

![alt text](image.png)

---

## 5. 实验总结 (Key Takeaways)
1.  **验证成功**：成功利用 GDB 验证了 GmSSL/OpenSSL 是基于**事件驱动的状态机模型**运行的。
2.  **路径验证**：GDB 能够成功加载符号，证明 Day 1 的编译安装（`install` 目录和 `LD_LIBRARY_PATH` 配置）完全正确。
3.  **技能解锁**：掌握了 `gdb --args`、`break` (pending)、`bt` 三个核心指令，具备了分析底层 C 代码运行时状态的能力。