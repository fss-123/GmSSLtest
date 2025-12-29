# Week 5 - Day 5: Nginx 与 GmSSL 源码级深度集成

## 1. 实验背景与目标
* **背景**：
    * 普通的 Nginx（如通过 `apt` 安装的版本）默认链接的是系统自带的 OpenSSL 库，不支持中国国家标准的加密算法（SM2/SM3/SM4）。
    * 想要让 Web 服务器支持国密 HTTPS，必须将 **GmSSL** 作为加密引擎集成到 Nginx 中。
* **核心挑战**：
    * Nginx 不支持直接加载已编译好的 GmSSL 动态库（.so）。
    * Nginx 必须通过 **静态链接 (Static Linking)** 的方式，在编译 Nginx 自身的过程中，读取 GmSSL 的 **源代码**，将其编译进 Nginx 的二进制文件中。
* **目标**：
    * 下载 Nginx 1.24.0 源码。
    * 配置编译参数，使其指向 GmSSL 源码目录。
    * 成功编译并安装支持国密算法的 Nginx。

## 2. 环境信息
* **操作系统**: WSL Ubuntu 22.04 LTS (Root 用户)
* **Nginx 版本**: 1.24.0 (Stable)
* **GmSSL 版本**: 2.5.4 (基于 OpenSSL 1.1.0d 架构)
* **关键目录**:
    * **工作根目录**: `/root/gmssl-study/day5`
    * **GmSSL 源码库**: `/root/gmssl-study/source/GmSSL` (核心原材料)
    * **Nginx 安装位置**: `/root/gmssl-study/day5/nginx-gmssl` (成品存放处)

---

## 3. 详细操作步骤 (Step-by-Step)

### 第一步：环境准备与依赖安装
Nginx 的 HTTP 模块处理请求需要正则库 (PCRE)，页面压缩需要 zip 库 (zlib)。

```bash
# 1. 建立今日的独立工作目录，防止文件混乱
cd ~/gmssl-study
mkdir -p day5
cd day5

# 2. 更新软件源并安装 Nginx 编译所需的依赖库
apt update
apt install libpcre3 libpcre3-dev zlib1g zlib1g-dev -y



第二步：获取 Nginx 源码
我们需要从 Nginx 官网下载源码包，而不是安装二进制包。

Bash

# 1. 下载 Nginx 1.24.0 稳定版源码
wget [https://nginx.org/download/nginx-1.24.0.tar.gz](https://nginx.org/download/nginx-1.24.0.tar.gz)

# 2. 解压源码包
tar -zxvf nginx-1.24.0.tar.gz

# 3. 进入解压后的源码目录
cd nginx-1.24.0

第三步：配置编译参数 (Configure) —— 【核心步骤】
这一步会生成 Makefile，决定了 Nginx 将具备哪些功能。这是集成 GmSSL 的关键。

执行如下命令：

Bash

./configure \
  --prefix=/root/gmssl-study/day5/nginx-gmssl \
  --with-http_ssl_module \
  --with-openssl=/root/gmssl-study/source/GmSSL \
  --with-cc-opt="-g -O0" \
  --with-ld-opt="-g"

参数深度解析：
--prefix=/root/gmssl-study/day5/nginx-gmssl:

含义: 指定编译好的 Nginx 安装到哪个目录。

目的: 我们将其隔离在 day5 目录下，而不是安装到系统的 /usr/local/nginx，这样方便学习和随时删除，不污染系统。

--with-http_ssl_module:

含义: 启用 HTTPS 支持。没有它，Nginx 只能跑 HTTP。

--with-openssl=/root/gmssl-study/source/GmSSL:

含义: 指定加密库的源代码路径。

重要性: 必须指向包含 .c 和 .h 文件的 源码目录 (Source)，绝不能指向 Day 1 编译出来的 install 目录。Nginx 会进入这个目录，使用自己的规则重新编译 GmSSL。

--with-cc-opt="-g -O0":

含义: 告诉编译器加入调试信息 (-g) 并且不要优化代码 (-O0)。

目的: 如果未来我们需要用 GDB 调试 Nginx，这些信息能让我们看清变量的值。


第四步：编译与安装 (Make & Install)
这一步最耗时，因为计算机在同时编译 Nginx 和 GmSSL 的所有代码。

Bash

# 1. 开始编译 (Compile)
# 这一步会把数万行 C 代码翻译成机器码
make

# 2. 安装 (Install)
# 把生成的可执行文件和配置文件复制到 --prefix 指定的目录
make install