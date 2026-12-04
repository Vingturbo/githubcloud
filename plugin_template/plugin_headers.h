#pragma once

// ---------- 导出宏 ----------
#ifdef _WIN32
    #define PLUGIN_EXPORT __declspec(dllexport)
#else
    #define PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

// ---------- ABI 版本 ----------
// 修改 GHCD_PluginInitFuncPtr 布局或 GHCD_HookFunc 签名时递增。
#define GHCD_PLUGIN_ABI_VERSION 1

// ---------- hook 回调签名 ----------
//   hook_name  被触发的 hook 名称
//   user_data  注册时传入的自定义参数，原样带回
//   data       宿主传递的数据，具体含义由 hook 定义，可为 NULL
typedef void (*GHCD_HookFunc)(const char *hook_name,
                              const char *user_data,
                              void       *data);

typedef struct GHCD_PluginInitFuncPtr {
    void *_loadBinPlugin;
    void *_hook;
    void *_regHook;
} GHCD_PluginInitFuncPtr;

typedef void (*GHCD_LoadBinPluginFn)(const char *pluginFileName);
typedef void (*GHCD_HookFn)(const char *hook_name);
typedef void (*GHCD_RegHookFn)(const char  *hook_name,
                               GHCD_HookFunc fun,
                               const char  *user_data);

// ---------- 插件初始化函数类型 ----------
typedef void (*GHCD_GInit)(GHCD_PluginInitFuncPtr);

static inline GHCD_LoadBinPluginFn GHCD_AsLoadBinPlugin(void *p) {
    return (GHCD_LoadBinPluginFn)p;
}
static inline GHCD_HookFn GHCD_AsHook(void *p) {
    return (GHCD_HookFn)p;
}
static inline GHCD_RegHookFn GHCD_AsRegHook(void *p) {
    return (GHCD_RegHookFn)p;
}