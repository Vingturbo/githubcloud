#pragma once
#include <filesystem>
#include <string>

#include "cds.hpp"

namespace util
{
    extern cds::Root profile_cds_node;
    extern std::filesystem::path user_config_path;
    extern std::filesystem::path profile_local_index;
    extern std::filesystem::path profile_config_path;
    extern std::filesystem::path ghcd_user_dir;
    extern std::string user_config_content;
    extern std::string profile_local_index_content;
    extern std::string profile_config_content;

    std::string exec_command(const std::string &cmd);
    std::string resolve_value(const std::string &raw_val);
    void message_out(const std::string &message_id);
    void load_online_config(const std::string &online_config_URL);
    void debug_log(const std::string &message);
    void debug_print(const std::string &message);
    void debugLogPrintf(const char *format, ...);
    void load_config();
    std::string configFetch(const std::string &key, const std::string &dv = "");
    void write_file(const std::filesystem::path &path, const std::string content);
} // namespace util