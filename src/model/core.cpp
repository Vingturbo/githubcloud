#include "core.hpp"
#include "caCert.hpp"
#include "config.hpp"
#include "util.hpp"
#include <cstdarg>
#include <cstddef>
#include <string>

namespace core
{
    struct mg_str coreCaCert{.buf = (char *)caCertCharA, .len = caCertCharA_len};
    mg_mgr g_mgr;
    struct mg_iobuf mgLogDebug;
    void coreInit()
    {
        // mg_log_set(MG_LL_VERBOSE);
        mg_log_set(std::stoi(util::configFetch("ad028feb7dcae3ff3257d38044766bc0", "0")));
        mg_iobuf_init(&mgLogDebug, 64, 64);
        if (util::configFetch("8c95c94e0ee5fb5f19eda3e2ba2c0934") == "yes")
            mg_log_set_fn(
                [](char c, void *)
                {
                    if (mgLogDebug.len == 0)
                        mg_iobuf_add(&mgLogDebug, 0, "mongoose Log: ", 14);
                    if (c == '\n')
                    {
                        util::debugLogPrintf("%.*s", mgLogDebug.len, mgLogDebug.buf);
                        mgLogDebug.len = 0;
                        return;
                    }
                    mg_iobuf_add(&mgLogDebug, mgLogDebug.len, &c, 1);
                    return;
                },
                nullptr);
        mg_mgr_init(&g_mgr);
        mg_boot_timestamp_ms = (uint64_t)time(NULL) * 1000;

        std::filesystem::path dcaPATH = util::ghcd_user_dir / "GHCDcaCert.pem";
        std::string caPATH = util::configFetch("43a3bc526460ff2e5c1a3ffb7f4ad5ff", dcaPATH);
        std::ifstream caFile(caPATH, std::ios::binary);
        if (caFile)
        {
            size_t tmplen;
            char *tmp = (char *)malloc(tmplen = (size_t)std::filesystem::file_size(caPATH));
            if (tmp)
            {
                coreCaCert.buf = tmp;
                coreCaCert.len = tmplen;
                caFile.read(coreCaCert.buf, coreCaCert.len);
            }
        }
    }
    struct wpg
    {
        std::string httpMessage;
        uint8_t httped;
        const char *furl;
        std::string rq;
    };
    std::string httpFetch(const char *url, const char *format, ...)
    {
        util::debugLogPrintf("Requests HTTP For: \"%s\"", url);
        struct wpg wg{};
        wg.furl = url;
        wg.httped = 0;
        va_list ap, ap_copy;
        va_start(ap, format);
        va_copy(ap_copy, ap);
        wg.rq.resize(vsnprintf(NULL, 0, format, ap) + 1);
        vsnprintf(wg.rq.data(), wg.rq.size(), format, ap_copy);
        va_end(ap);
        va_end(ap_copy);
        struct mg_mgr tmp_mgr;
        mg_mgr_init(&tmp_mgr);
        mg_http_connect(
            &tmp_mgr, url,
            [](mg_connection *c, int ev, void *ev_data)
            {
                struct wpg *wg = (struct wpg *)c->fn_data;
                struct mg_str host = mg_url_host(wg->furl);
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
                        mg_printf(c, wg->rq.c_str());
                    }
                }
                else if (ev == MG_EV_TLS_HS)
                {
                    mg_printf(c, wg->rq.c_str());
                }
                else if (ev == MG_EV_HTTP_MSG)
                {
                    auto *hm = (struct mg_http_message *)ev_data;
                    wg->httpMessage.assign(hm->message.buf, hm->message.len);
                    wg->httped = 1;
                }
                else if (ev == MG_EV_CLOSE)
                {
                    wg->httped = 1;
                }
            },
            &wg);
        while (!wg.httped)
        {
            mg_mgr_poll(&tmp_mgr, 100);
        }
        mg_mgr_free(&tmp_mgr);
        util::debug_log("--------Requests HTTP Return--------");
        util::debug_print(wg.httpMessage);
        util::debug_log("====================================");
        return wg.httpMessage;
    }
    uint8_t repoHave()
    {
        if (!config::has("db2ada0e14dd97338dab6f0f0d4aec3f"))
        {
            util::message_out("2e113952d9a6a2c6055c61f2fd8777a2");
            return 0;
        }
        std::string userURL = "https://api.github.com/users/" + util::configFetch("db2ada0e14dd97338dab6f0f0d4aec3f");
        std::string userR = core::httpFetch(userURL.c_str(),
                                            "GET /user/%s HTTP/1.1\r\n"
                                            "Host: api.github.com\r\n"
                                            "User-Agent: %s\r\n"
                                            "X-GitHub-Api-Version: 2026-03-10\r\n"
                                            "Accept: application/vnd.github+json\r\n\r\n",
                                            util::configFetch("db2ada0e14dd97338dab6f0f0d4aec3f").c_str(),
                                            util::configFetch("91f93a9da97c61625800eb96b517d1e8").c_str());
        struct mg_http_message userHttpP;
        mg_http_parse(userR.c_str(), userR.length(), &userHttpP);
        if (userHttpP.uri.buf[0] != '2')
        {
            util::message_out("2e113952d9a6a2c6055c61f2fd8777a2");
            return 0;
        }
        config::set("6465e14cfa2594399c08a60a0e14cb3e", mg_json_get_tok(userHttpP.body, "$.type").buf);
        // TODO: 没有写完的函数
        return 0;
    }
} // namespace core