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
#include <fstream>

namespace core
{
    extern mg_mgr g_mgr;
    extern struct mg_str coreCaCert;
    void coreInit();
    std::string httpFetch(const char *url, const char *fmt, ...);
    uint8_t repoHave();
}