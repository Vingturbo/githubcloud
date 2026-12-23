#include "util.hpp"
#include "../lib/mongoose/mongoose.h"
#include "cds.hpp"
#include "config.hpp"
#include "core.hpp"
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <mutex>
#include <queue>
#include <string>

// 如果 Windows 下需要
#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

namespace util
{
    std::filesystem::path user_config_path;
    std::filesystem::path profile_local_index;
    std::filesystem::path profile_config_path;
    std::filesystem::path ghcd_user_dir;

    std::string user_config_content;
    std::string profile_local_index_content;
    std::string profile_config_content;

    cds::Root profile_cds_node = cds::create();

    std::map<std::string, std::string> bang_cache;

    std::mutex debugLogMutex;
    std::queue<std::string> debugLogQueue;

    std::string exec_command(const std::string &cmd)
    {
        std::string result;
        char buffer[128];

        FILE *pipe = popen(cmd.c_str(), "r");
        if (!pipe)
            return "";

        while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
        {
            result += buffer;
        }
        pclose(pipe);

        // 抹掉末尾的换行符
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r'))
        {
            result.pop_back();
        }
        return result;
    }

    // 核心：解析参数值
    std::string resolve_value(const std::string &raw_val)
    {
        // 1. 如果长度小于2，或者不以 @ 开头，说明是不合规的垃圾
        if (raw_val.length() < 2 || raw_val[0] != '@')
        {
            return "";
        }

        // 2. 判断前缀
        if (raw_val[1] == '@')
        {
            // @@ 字面量，直接切掉前两个字符
            return raw_val.substr(2);
        }
        else
        {
            if (config::get("91de27d37ac04464d4f8fd53afd0c2bc") != "@@yes")
            {
                util::message_out("8a94c5bae8543a47fb0b5dcdc86240e4");
                return "";
            }
            if (raw_val[1] == '_')
            {
                // @_ 每次执行
                return exec_command(raw_val.substr(2));
            }
            else if (raw_val[1] == '!')
            {
                std::string cmd = raw_val.substr(2);

                if (bang_cache.count(cmd) == 0)
                {
                    bang_cache[cmd] = exec_command(cmd);
                }
                return bang_cache[cmd];
            }
        }

        // 3. 如果写了单 @ 之类的奇怪东西，原样返回，让它去后面报错
        return "";
    }

    void message_out(const std::string &message_id)
    {
        std::cerr << util::resolve_value(config::get(message_id)) << std::endl;
    }

    void load_online_config(const std::string &online_config_URL)
    {
        if (online_config_URL.starts_with("data:"))
        {
            std::string raw_data = online_config_URL.substr(online_config_URL.find(',') + 1);
            if (online_config_URL.substr(0, online_config_URL.find(',')).find(";base64") != std::string::npos)
            {
                std::string Db64;
                Db64.resize(raw_data.size() / 4 * 3 + 1);
                Db64.resize(mg_base64_decode(raw_data.c_str(), raw_data.size(), (char *)Db64.data(), Db64.size()));
                config::parse_ksv_string(Db64, 132);
            }
            else
            {
                config::parse_ksv_string(raw_data, 132);
            }
        }
        else if (online_config_URL.starts_with("file://"))
        {
            std::string file_path = online_config_URL.substr(7);
            std::ifstream file(file_path, std::ios::binary);
            if (file)
            {
                std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                config::parse_ksv_string(content, 132);
            }
        }
        else
        {
            struct mg_mgr tmp_mgr;
            mg_mgr_init(&tmp_mgr);
            uint8_t httped = 0;
            static std::string URLneibudeshiqingjiushizheyangde = online_config_URL;
            mg_http_connect(
                &tmp_mgr, online_config_URL.c_str(),
                [](mg_connection *c, int ev, void *ev_data)
                {
                    struct mg_str host = mg_url_host(URLneibudeshiqingjiushizheyangde.c_str());
                    struct mg_str uri = mg_str_s(mg_url_uri(URLneibudeshiqingjiushizheyangde.c_str()));
                    if (ev == MG_EV_CONNECT)
                    {
                        if (c->is_tls)
                        {
                            struct mg_tls_opts opts = {};
                            opts.ca = core::coreCaCert;
                            opts.name = host;
                            mg_tls_init(c, &opts);
                        }
                        else
                        {
                            mg_printf(
                                c,
                                "GET %.*s HTTP/1.1\r\nHost: %.*s\r\nConnection: close\r\nUser-Agent: GHCD/1.0\r\n\r\n",
                                (int)uri.len, uri.buf, (int)host.len, host.buf);
                        }
                    }
                    else if (ev == MG_EV_TLS_HS)
                    {
                        mg_printf(
                            c, "GET %.*s HTTP/1.1\r\nHost: %.*s\r\nConnection: close\r\nUser-Agent: GHCD/1.0\r\n\r\n",
                            (int)uri.len, uri.buf, (int)host.len, host.buf);
                    }
                    else if (ev == MG_EV_HTTP_MSG)
                    {
                        auto *hm = (struct mg_http_message *)ev_data;
                        std::string content(hm->body.buf, hm->body.len);
                        config::parse_ksv_string(content, 132);
                        *(uint8_t *)c->fn_data = 1;
                    }
                    else if (ev == MG_EV_CLOSE)
                    {
                        *(uint8_t *)c->fn_data = 1;
                    }
                },
                &httped);
            while (!httped)
            {
                mg_mgr_poll(&tmp_mgr, 100);
            }
            mg_mgr_free(&tmp_mgr);
        }
    }

    void debug_log(const std::string &message)
    {
        std::lock_guard<std::mutex> lock(debugLogMutex);

        // 1. 获取当前时间点
        auto now = std::chrono::system_clock::now();

        // 2. 获取毫秒部分
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

        // 3. 获取秒级时间并转为 UTC 的 tm 结构体 (因为末尾是 Z，必须用 gmtime)
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm tm = *std::gmtime(&t);

        // 4. 格式化输出
        char buf[32];

        // 先格式化 年月日T时分秒
        std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &tm);
        std::ostringstream oss;
        oss << "[DEBUG " << buf << '.' << std::setfill('0') << std::setw(3) << ms.count() << "Z] " << message;
        debugLogQueue.push(oss.str() + "\n");
        if (util::resolve_value(config::get("701998cfd3d1ff0378375a9826fd9edd", "", (uint8_t)0)) == "yes")
        {
            for (; !debugLogQueue.empty(); debugLogQueue.pop())
            {
                std::cerr << debugLogQueue.front();
            }
        }
    }

    void debug_print(const std::string &message)
    {
        if (util::resolve_value(config::get("701998cfd3d1ff0378375a9826fd9edd")) == "yes")
            std::cerr << message << std::endl;
    }

    void debugLogPrintf(const char *format, ...)
    {
        std::string log;
        va_list ap, ap_copy;
        va_start(ap, format);
        va_copy(ap_copy, ap);
        log.resize(vsnprintf(NULL, 0, format, ap) + 1);
        vsnprintf(log.data(), log.size(), format, ap_copy);
        va_end(ap);
        va_end(ap_copy);
        debug_log(log.c_str());
    }

    void load_config()
    {
#if defined(_WIN32) // 设定配置文件路径
        auto system_config_path = std::filesystem::path(getenv("ProgramData")) / "ghcd" / "system.ksv";
        auto i18n_file_path = std::filesystem::path(getenv("ProgramData")) / "ghcd" / "i18n";
        user_config_path = std::filesystem::path(getenv("LOCALAPPDATA")) / "ghcd" / "user.ksv";
        profile_local_index = std::filesystem::path(getenv("LOCALAPPDATA")) / "ghcd" / "profile.cds";
        auto profile_root = std::filesystem::path(getenv("USERPROFILE")) / ".ghcd" / "profile";
        ghcd_user_dir = std::filesystem::path(getenv("USERPROFILE")) / ".ghcd";
#else
        auto system_config_path = std::filesystem::path("/etc/ghcd/system.ksv");
        auto i18n_file_path = std::filesystem::path("/etc/ghcd/i18n");
        const char *xdg = getenv("XDG_CONFIG_HOME");
        const char *home = getenv("HOME");
        std::filesystem::path config_root;
        if (xdg && *xdg)
            config_root = xdg;
        else
            config_root = std::filesystem::path(home) / ".config";
        user_config_path = config_root / "ghcd" / "user.ksv";
        profile_local_index = config_root / "ghcd" / "profile.cds";
        auto profile_root = std::filesystem::path(getenv("HOME")) / ".ghcd" / "profile";
        ghcd_user_dir = std::filesystem::path(getenv("HOME")) / ".ghcd";
#endif
        debugLogPrintf("GHCD User Dir: %s", ghcd_user_dir.c_str());
        debugLogPrintf("Config Root: %s", config_root.c_str());
        debugLogPrintf("System Config File Path: %s", system_config_path.c_str());
        debugLogPrintf("User Config File Path: %s", user_config_path.c_str());
        debugLogPrintf("Profile Index File Path: %s", profile_local_index.c_str());
        debugLogPrintf("I18N File Root: %s", i18n_file_path.c_str());
        // 加载配置文件
        std::ifstream system_config_file(
            system_config_path); // Linux下/etc/ghcd/system.ksv;Windows下C:\ProgramData\ghcd\system.ksv    系统级配置
        std::ifstream user_config_file(
            user_config_path); // Linux下~/.config/ghcd/user.ksv,或者$xdg_CONFIG_HOME/ghcd/user.ksv;windows下C:\Users\<username>\AppData\Local\ghcd\user.ksv
                               // 用户配置
        std::ifstream profile_local_index_file(
            profile_local_index); // Linux下~/.config/ghcd/profile.cds,或者$xdg_CONFIG_HOME/ghcd/profile.cds;windows下C:\Users\<username>\AppData\Local\ghcd\profile.cds
                                  // 分区配置文件的索引文件
        std::string system_config_content((std::istreambuf_iterator<char>(system_config_file)),
                                          std::istreambuf_iterator<char>());
        user_config_content =
            std::string((std::istreambuf_iterator<char>(user_config_file)), std::istreambuf_iterator<char>());
        profile_local_index_content =
            std::string((std::istreambuf_iterator<char>(profile_local_index_file)), std::istreambuf_iterator<char>());
        config::parse_ksv_string(system_config_content, 128);
        debugLogPrintf("--------System Config File Load Content--------");
        debug_print(system_config_content);
        debugLogPrintf("===============================================");
        config::parse_ksv_string(user_config_content, 129);
        debugLogPrintf("--------User Config File Load Content--------");
        debug_print(user_config_content);
        debugLogPrintf("=============================================");
        cds::load(profile_cds_node, profile_local_index_content); // 加载分区索引文件
        debugLogPrintf("--------Profile Index File Load Content--------");
        debug_print(cds::get_cds_tree(profile_cds_node));
        debugLogPrintf("===============================================");
        if (cds::fetch(profile_cds_node, {"profile_name_index_list",
                                          resolve_value(config::get("bcf53b4b68691525f217aa8150dc6c6b"))}) == "enabled")
        {
            profile_config_path =
                profile_root / resolve_value(config::get("bcf53b4b68691525f217aa8150dc6c6b")) /
                "profile.ksv"; // Linux下~/.ghcd/profile/<profile_name>/profile.ksv;windows下C:\Users\<username>\.ghcd\profile\<profile_name>\profile.ksv
                               // 分区配置文件
            debugLogPrintf("Profile Config File Path: %s", profile_config_path.c_str());
            std::ifstream profile_config_file(profile_config_path);
            profile_config_content =
                std::string((std::istreambuf_iterator<char>(profile_config_file)), std::istreambuf_iterator<char>());
            config::parse_ksv_string(profile_config_content, 130);
            debugLogPrintf("--------Profile Config File Load Content--------");
            debug_print(profile_config_content);
            debugLogPrintf("================================================");
        }

        // 加载i18n文件
        std::ifstream i18n_file(
            i18n_file_path /
            (util::resolve_value(config::get("7a0878a7274ff0e69326ae63ce7f87c2", "@@zh_CN.utf8")) + ".i18n.ksv"));
        std::string i18n_config((std::istreambuf_iterator<char>(i18n_file)), std::istreambuf_iterator<char>());
        config::parse_ksv_string(i18n_config, 125);
        debugLogPrintf("--------I18N Config File Load Content--------");
        debug_print(i18n_config);
        debugLogPrintf("=============================================");
    }

    std::string configFetch(const std::string &key, const std::string &dv)
    {
        return resolve_value(config::get(key, "@@" + dv));
    }

    void write_file(const std::filesystem::path &path, const std::string content)
    {
        std::error_code e;
        std::filesystem::create_directories(path.parent_path(), e);
        std::ofstream f(path, std::ios::binary);
        f.write(content.data(), content.size());
        f.flush();
    }
} // namespace util