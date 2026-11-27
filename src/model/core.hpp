// 程序的核心处理函数，包括网络处理，密码学处理，多线程通信和管理等
#pragma once
#include "../lib/monocypher/monocypher.h"
#include "../lib/mongoose/mongoose.h"
#include "../lib/xxhash/xxhash.h"
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <mutex>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>

namespace core
{
    struct InetWorkRegMsg_t
    {
        // 创建时预设定数据
        std::string url;     // 文件URL
        uint8_t key[32];     // ChaCha20 密钥
        uint8_t nonce[8];    // ChaCha20 作为nonce的时间戳
        FILE *out = nullptr; // 文件指针

        // 队列和队列的锁
        std::deque<uint8_t> queue;
        std::mutex queue_mutex;

        // 回调队列操作任务完成后的函数调用
        void (*fn)(InetWorkRegMsg_t *) = nullptr;

        // ---- fn_data：结构体内保留，外部注册时传入 ----
        void *fn_data = nullptr; // 棍木

        // ---- 计数器：解密线程单写，无锁 ----
        uint64_t counter = 0;   // ChaCha20 块计数器
        uint64_t processed = 0; // 已解密字节数，counter = processed / 64

        // ---- 网络线程写，解密线程读 ----
        std::atomic<bool> finished{false}; // 正常断开连接
        std::atomic<bool> error{false};    // 网络错误断开连接

        bool header_consumed = false; // 头部是否已消费完
    };
    // 全局状态，公开可见，可迁移
    extern mg_mgr g_mgr;
    extern std::vector<InetWorkRegMsg_t *> g_tasks;
    extern std::mutex g_tasks_mutex;

    // 辅助函数，公开
    const uint8_t *find_crlfcrlf(const uint8_t *p, size_t n);
    void enqueue(InetWorkRegMsg_t *msg, const uint8_t *data, size_t len);

    // Mongoose 回调
    void on_event(mg_connection *c, int ev, void *ev_data);

    // 注册任务
    void RegInetWork(InetWorkRegMsg_t &WorkMsg);

    // 任务表操作
    std::vector<InetWorkRegMsg_t *> snapshot_tasks();
    void remove_task(InetWorkRegMsg_t *msg);
}