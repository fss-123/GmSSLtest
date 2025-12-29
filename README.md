# Week 5 技术实战报告：构建基于 GmSSL 的国密算法全链路实验平台

**实验环境**: WSL Ubuntu 22.04 LTS
**核心组件**: GmSSL v2 (OpenSSL 1.1.1 架构), Nginx 1.24.0, GDB 12.1

---

## 📖 1. 项目概述 (Executive Summary)
本项目旨在从底层源码构建一套完全可控、符合中国国家密码局标准 (GM/T) 的实验环境。通过源码编译、动态调试、算法逻辑修改、插件开发及系统集成等手段，实现了从底层加密算法 (SM4) 到上层应用协议 (GMTLS/HTTPS) 的全链路贯通。该平台为后续进行“联邦学习安全增强”及“侧信道攻击”研究提供了可定制的底层支撑。

---

## 📂 2. 目录结构规范
为了保证实验的可复现性，本项目采用以下目录结构：

```text
/root/gmssl-study/
├── source/         # GmSSL 原始源代码 (用于 Nginx 静态集成 & 算法修改)
├── install/        # 编译产物 (包含 bin, lib, include)
├── day2/           # GDB 调试工作区
├── day3/           # 算法魔改验证区
├── day4/           # Engine 插件代码区
├── day5/           # Nginx 源码编译工作区
│   └── nginx-gmssl/# Nginx 最终部署目录
├── day6/           # 国密 PKI 证书仓库
└── scripts/        # 自动化验证脚本


Day 1: 源码编译与独立环境构建
目标: 摆脱系统自带 OpenSSL 限制，构建独立版本 GmSSL。

技术原理:

源码安装: 通过 config 生成 Makefile，定制编译选项。

动态库隔离: 利用 LD_LIBRARY_PATH 环境变量，劫持系统加载器，使其优先加载私有目录下的动态库 (.so)。

核心操作:

Bash

# 1. 下载并切换到 V2 分支
git clone [https://github.com/guanzhi/GmSSL.git](https://github.com/guanzhi/GmSSL.git) source/GmSSL
cd source/GmSSL
git checkout -b v2 origin/GmSSL-v2

# 2. 配置与编译 (指定私有路径)
./config --prefix=/root/gmssl-study/install --openssldir=/root/gmssl-study/install/ssl
make
make install

# 3. 环境变量配置 (关键修复步骤)
# 解决 "error while loading shared libraries"
export LD_LIBRARY_PATH=/root/gmssl-study/install/lib:$LD_LIBRARY_PATH


Day 2: GDB 动态调试与协议透视
目标: 验证 SSL 握手流程及底层函数调用。

技术原理:

GDB Ptrace: 利用调试器挂钩进程内存。

Pending Breakpoint: 对尚未加载的动态库 (libssl.so) 中的函数设置断点。

调用栈 (Backtrace): 验证握手过程是由 state_machine (状态机) 驱动的。

核心操作:

Bash

# 1. 启动调试模式
# --args: 将参数传递给被调试程序
gdb --args /root/gmssl-study/install/bin/gmssl s_client -connect [www.baidu.com:443](https://www.baidu.com:443)

# 2. GDB 交互指令
(gdb) break ssl3_read_bytes  # 断点设置在底层读取函数
(gdb) run                    # 运行
(gdb) bt                     # 查看函数调用栈，寻找 state_machine



Day 3: 源码级算法魔改 (SM4 减轮)
目标: 验证对底层算法逻辑的控制力 (模拟轻量化或故障注入)。

技术原理:

分组密码迭代: 标准 SM4 为 32 轮非平衡 Feistel 结构。

增量编译: 修改 .c 后，make 仅重编变动部分，快速生效。

核心操作:

修改源码: 编辑 crypto/sm4/sm4.c，将加密循环 for(i=0; i<32; i++) 改为 i<16。

重编: 在源码目录执行 make && make install。

验证:

Bash

# 此时生成的密文应与标准 SM4 密文完全不同
gmssl sms4 -e -in plain.txt -out modified.enc -K <Key> -iv <IV>




Day 4: Engine 插件机制开发
目标: 实现“接口与实现分离”，通过动态加载库扩展加密功能。

技术原理:

OpenSSL Engine: 允许运行时动态加载 .so 作为加密后端。

fPIC: 编译动态库必须使用位置无关代码 (Position Independent Code)。

核心操作:

编写 Engine: 创建 my_engine.c，实现 bind 和 init 函数。

编译动态库:

Bash

# 注意链接 -lcrypto (GmSSL V2 核心库名)
gcc -fPIC -shared -o my_engine.so my_engine.c \
    -I /root/gmssl-study/install/include \
    -L /root/gmssl-study/install/lib \
    -lcrypto
加载测试:

Bash

# 注意参数顺序: dynamic 引擎名在最后
gmssl engine -t -c \
    -pre SO_PATH:./my_engine.so \
    -pre ID:myengine \
    -pre LOAD \
    dynamic



Day 5: Nginx 源码级集成
目标: 构建支持国密算法 (SM2/SM3/SM4) 的 Web 服务器。

技术原理:

静态链接: Nginx 不支持动态加载 OpenSSL，必须在编译时将加密库源码“焊死”在 Nginx 二进制文件中。

源码依赖: --with-openssl 必须指向 Source 目录。

核心操作:

Bash

# 1. 下载 Nginx 1.24.0 源码
# 2. 配置 (指向 GmSSL 源码路径)
./configure \
  --prefix=/root/gmssl-study/day5/nginx-gmssl \
  --with-http_ssl_module \
  --with-openssl=/root/gmssl-study/source/GmSSL

# 3. 编译安装
make && make install

# 4. 验证
./nginx -V  # 输出必须包含 "built with GmSSL"






Day 6: 国密证书签发与全链路通信
目标: 实现端到端国密加密通信 (GMTLS)。

技术原理:

国密 PKI: 使用 SM2 椭圆曲线算法生成密钥对和证书。

国密套件: 配置 SM2-WITH-SMS4-SM3 (认证/交换-加密-哈希)。

协议隔离: 普通浏览器 (TLS+RSA) 因算法不匹配被拒绝，仅国密客户端可连接。

核心操作:

自建 CA: gmssl sm2 -genkey -> gmssl req -new -x509.

签发 Server 证书: gmssl req -> gmssl x509.

Nginx 配置 (nginx.conf):

Nginx

server {
    listen 443 ssl;
    ssl_certificate .../server.crt;
    ssl_certificate_key .../server.key;
    # 强制指定国密套件
    ssl_ciphers SM2-WITH-SMS4-SM3:ECDHE-SM2-WITH-SMS4-SM3;
    ssl_protocols TLSv1.1 TLSv1.2;
}
连接验证:

Bash

gmssl s_client -connect localhost:443
# 成功标志: Cipher : SM2-WITH-SMS4-SM3