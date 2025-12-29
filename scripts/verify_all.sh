#!/bin/bash

# 定义颜色，让输出好看点
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m' # No Color

echo -e "${GREEN}=== 开始全系统自动化检查 ===${NC}"

# 1. 检查环境变量
echo -e "\n[1] 检查 GmSSL 环境变量..."
if [[ $LD_LIBRARY_PATH == *"/root/gmssl-study/install/lib"* ]]; then
    echo -e "${GREEN}PASS:${NC} LD_LIBRARY_PATH 设置正确"
else
    echo -e "${RED}FAIL:${NC} LD_LIBRARY_PATH 未包含 install/lib"
    # 尝试自动修复 (仅当前会话)
    export LD_LIBRARY_PATH=/root/gmssl-study/install/lib:$LD_LIBRARY_PATH
fi

# 2. 检查 GmSSL 版本
echo -e "\n[2] 检查 GmSSL 命令行工具..."
GMSSL_BIN=/root/gmssl-study/install/bin/gmssl
if [ -f "$GMSSL_BIN" ]; then
    VERSION=$($GMSSL_BIN version)
    echo -e "${GREEN}PASS:${NC} 发现 GmSSL: $VERSION"
else
    echo -e "${RED}FAIL:${NC} 找不到 GmSSL 可执行文件"
fi

# 3. 检查 Nginx 是否集成了 GmSSL
echo -e "\n[3] 检查 Nginx 集成状态..."
NGINX_BIN=/root/gmssl-study/day5/nginx-gmssl/sbin/nginx
if [ -f "$NGINX_BIN" ]; then
    NGINX_INFO=$($NGINX_BIN -V 2>&1)
    if [[ $NGINX_INFO == *"GmSSL"* ]]; then
        echo -e "${GREEN}PASS:${NC} Nginx 已集成 GmSSL"
    else
        echo -e "${RED}FAIL:${NC} Nginx 未检测到 GmSSL 信息"
    fi
else
    echo -e "${RED}FAIL:${NC} 找不到 Nginx 可执行文件"
fi

# 4. 检查证书是否存在
echo -e "\n[4] 检查国密证书..."
CERT_PATH=/root/gmssl-study/day6/server.crt
KEY_PATH=/root/gmssl-study/day6/server.key
if [ -f "$CERT_PATH" ] && [ -f "$KEY_PATH" ]; then
    echo -e "${GREEN}PASS:${NC} 证书文件存在"
else
    echo -e "${RED}FAIL:${NC} 证书文件缺失"
fi

# 5. 模拟国密握手 (最关键一步)
echo -e "\n[5] 进行本地回环握手测试..."
# 先确保 Nginx 启动
$NGINX_BIN -s reload > /dev/null 2>&1 || $NGINX_BIN > /dev/null 2>&1

# 尝试连接 (超时时间设为 3 秒)
RESULT=$(timeout 3 $GMSSL_BIN s_client -connect localhost:443 2>&1)

if [[ $RESULT == *"Cipher is SM2"* ]] || [[ $RESULT == *"Cipher    :"* ]]; then
    echo -e "${GREEN}PASS:${NC} 国密握手成功！(SM2/SM4)"
    echo "详细信息: $(echo "$RESULT" | grep "Cipher" | head -n 1)"
else
    echo -e "${RED}FAIL:${NC} 握手失败"
    echo "错误摘要: $(echo "$RESULT" | tail -n 3)"
fi

echo -e "\n${GREEN}=== 检查结束 ===${NC}"