# Week 5 - Day 6: 签发国密 SM2 证书与 Nginx 国密配置实战

## 1. 实验目标
* **核心目的**：
    * 搭建一个符合中国国家密码局标准（GM/T）的 Web 服务器。
    * 验证 Nginx 能否正确加载 SM2 证书并执行 SM4 加密通信。
* **实验现象**：
    * **普通浏览器**（Chrome/Edge）：**无法连接**（报错 `ERR_SSL_VERSION_...`），证明服务器已拒绝非国密连接。
    * **国密客户端**（GmSSL）：**连接成功**，协商出 SM2/SM4 算法套件。

## 2. 环境信息
* **系统**: WSL Ubuntu 22.04 LTS
* **Nginx**: 1.24.0 (集成 GmSSL)
* **证书算法**: SM2 (椭圆曲线)
* **配置文件**: `/root/gmssl-study/day5/nginx-gmssl/conf/nginx.conf`

---

## 3. 详细操作步骤 (Step-by-Step)

### 第一步：建立自签名国密 CA
我们需要一个“发证中心”来签发 SM2 证书。

```bash
cd ~/gmssl-study/day6

# 1. 生成 CA 私钥 (SM2算法，设置密码为 123456)
/root/gmssl-study/install/bin/gmssl sm2 -genkey -out ca.key

# 2. 生成 CA 根证书 (有效期 10 年)
# 注意：Country Name 填 CN
/root/gmssl-study/install/bin/gmssl req -new -x509 -key ca.key -out ca.crt -days 3650
第二步：签发服务器证书
模拟网站管理员申请证书的过程。

Bash

# 1. 生成 Nginx 服务器私钥
/root/gmssl-study/install/bin/gmssl sm2 -genkey -out server.key

# 2. (可选) 去除私钥密码，方便 Nginx 启动
# /root/gmssl-study/install/bin/gmssl sm2 -in server.key -out server_nopass.key
# mv server_nopass.key server.key

# 3. 生成证书请求 (CSR)
# 注意：Common Name 填写 localhost
/root/gmssl-study/install/bin/gmssl req -new -key server.key -out server.csr

# 4. 使用 CA 签发最终证书
/root/gmssl-study/install/bin/gmssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial -out server.crt -days 365
第三步：配置 Nginx (开启国密模式)
修改 nginx.conf，强制使用国密套件。

关键配置项:

Nginx

server {
    listen 443 ssl;
    server_name localhost;

    ssl_certificate      /root/gmssl-study/day6/server.crt;
    ssl_certificate_key  /root/gmssl-study/day6/server.key;

    # 强制指定国密算法
    ssl_ciphers  SM2-WITH-SMS4-SM3:ECDHE-SM2-WITH-SMS4-SM3;
    ssl_protocols TLSv1.1 TLSv1.2;
}
第四步：启动与验证
Bash

# 检查配置
/root/gmssl-study/day5/nginx-gmssl/sbin/nginx -t

# 启动
/root/gmssl-study/day5/nginx-gmssl/sbin/nginx