#include <stdio.h>
#include <string.h>
#include <openssl/engine.h>

// 定义引擎的 ID (系统通过这个名字找到它)
static const char *engine_id = "myengine";
// 定义引擎的 昵称 (给人看的)
static const char *engine_name = "My First Test Engine for GmSSL";

// 这是引擎的初始化函数
static int my_engine_init(ENGINE *e) {
    printf("\n[MyEngine] 引擎正在初始化... (Init function called)\n");
    return 1; // 返回 1 表示成功
}

// 这是最关键的“绑定”函数
// 当 OpenSSL/GmSSL 尝试加载你的 .so 文件时，会首先调用这个函数
static int bind(ENGINE *e, const char *id) {
    if (id && (strcmp(id, engine_id) != 0)) {
        printf("[MyEngine] ID 不匹配!\n");
        return 0;
    }

    // 1. 设置 ID
    if (!ENGINE_set_id(e, engine_id)) {
        printf("[MyEngine] 设置 ID 失败\n");
        return 0;
    }
    
    // 2. 设置名字
    if (!ENGINE_set_name(e, engine_name)) {
        printf("[MyEngine] 设置 Name 失败\n");
        return 0;
    }

    // 3. 注册初始化函数
    if (!ENGINE_set_init_function(e, my_engine_init)) {
        printf("[MyEngine] 注册 Init 函数失败\n");
        return 0;
    }

    printf("\n[MyEngine] 引擎加载成功! (Bind function success)\n");
    return 1;
}

// 这两个宏是必须的，它们声明了动态库的入口点
// 就像 main() 函数一样，没有它们，GmSSL 找不到入口
IMPLEMENT_DYNAMIC_BIND_FN(bind)
IMPLEMENT_DYNAMIC_CHECK_FN()