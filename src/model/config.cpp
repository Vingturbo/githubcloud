#include "config.hpp"
#include "util.hpp"
#include <cstdio>
#include <iostream>
#include <sstream>

std::map<std::string, configItem> g_config;

namespace config
{
    void set(const std::string &key, const std::string &value, const uint8_t level)
    {
        // char s[5] = "255";
        // int f = sprintf(s, "%d", (int)level);
        // std::string g(s, f);
        // util::debug_log("hava try set value of \"" + key + "\" is \"" + value + "\" level is " + g);
        util::debugLogPrintf(60 + key.length() + value.length(), "Config I/O: have try set value of \"%s\" is \"%s\" level is %d",
                             key.c_str(), value.c_str(), level);
        if (key.length() != 32)
            return;
        if (!has(key) || g_config[key].configLevel <= level)
            g_config[key].configValue = value, g_config[key].configLevel = level;
    }

    std::string get(const std::string &key, const std::string &default_value, const uint8_t status)
    {
        if (status)
            util::debug_log("Config I/O: hava try fetch key is \"" + key + "\" default value is \"" + default_value + "\"");
        auto it = g_config.find(key);
        if (it != g_config.end())
        {
            return it->second.configValue;
        }
        return default_value;
    }

    bool has(const std::string &key)
    {
        return g_config.find(key) != g_config.end();
    }

    void print_all()
    {
        for (const auto &[key, value] : g_config)
        {
            std::cerr << key << " " << value.configValue << "\n";
        }
    }

    void parse_ksv_string(const std::string &content, const uint8_t level)
    {
        std::istringstream stream(content);
        std::string line;
        while (std::getline(stream, line))
        {
            if (line.empty())
                continue;
            if (line[0] == '#')
                continue;
            if (line[32] != ' ')
                continue;
            if (line[33] != '@')
                continue;
            set(line.substr(0, 32), line.substr(33), level);
        }
    }
} // namespace config