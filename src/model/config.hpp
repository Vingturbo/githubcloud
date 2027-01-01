#pragma once
#include <cstdint>
#include <map>
#include <string>

struct configItem
{
    std::string configValue;
    uint8_t configLevel;
};

// 声明全局配置 Map
extern std::map<std::string, configItem> g_config;

// 一些好用的工具函数声明
namespace config
{
    // 写入或覆盖配置
    void set(const std::string &key, const std::string &value, const uint8_t level = 127);

    // 获取配置，如果不存在则返回默认值
    std::string get(const std::string &key, const std::string &default_value = "", const uint8_t status = 1);

    // 检查某个键是否被“注册”（存在）
    uint8_t has(const std::string &key);

    // 打印所有已注册的配置（给你的 -Op @@enable_config 用的）
    void print_all();
    void parse_ksv_string(const std::string &content, const uint8_t level = 127);
    std::string change_ksv_string(std::string &content, const std::string change_string, const std::string r="");
} // namespace config