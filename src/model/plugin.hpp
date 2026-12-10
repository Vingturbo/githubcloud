#pragma once
#include "config.hpp"
#include "util.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

// 动态链接加载宏
#ifdef _WIN32
#include <windows.h>
typedef HMODULE dynlib_t;
#define dl_open(p, d) LoadLibraryA(p)
#define dl_sym(h, n) ((void *)GetProcAddress(h, n))
#else
#include <dlfcn.h>
typedef void *dynlib_t;
#define dl_open(p, d) dlopen(p, d)
#define dl_sym(h, n) dlsym(h, n)
#endif

// 动态链接库的文件扩展名
#ifdef _WIN32
#define D_PLUGIN_EXT ".dll"
#elif defined(__APPLE__)
#define D_PLUGIN_EXT ".dylib"
#else
#define D_PLUGIN_EXT ".so"
#endif

namespace plugin
{
    typedef void (*hookFunc)(const char *, // hook名称
                             const char *, // 用户的自定义传递参数
                             void *        // 数据结构体
    );
    void autoLoadBinPlugin();
    extern "C"
    {
        void loadBinPlugin(const char *pluginFileName);
        void hook(const char *hook_name);
        void regHook(const char *hook_name, hookFunc fun, const char *user_data);

        struct GHCD_PluginInitFuncPtr
        {
            void *_loadBinPlugin = reinterpret_cast<void *>(loadBinPlugin);
            void *_hook = reinterpret_cast<void *>(hook);
            void *_regHook = reinterpret_cast<void *>(regHook);
        };
    }
    typedef void (*GInit)(GHCD_PluginInitFuncPtr);
} // namespace plugin

struct hookFuncData
{
    plugin::hookFunc hook_ptr;
    const char *user_data;
};

// 全局变量
extern std::map<std::string, std::vector<hookFuncData>> hooks;