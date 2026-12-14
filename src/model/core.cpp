#include "core.hpp"
#include "caCert.hpp"
#include "util.hpp"
#include <cstddef>
#include <string>

namespace core
{
    struct mg_str coreCaCert{.buf = (char *)caCertCharA, .len = caCertCharA_len};
    mg_mgr g_mgr;
    void coreInit()
    {
        // mg_log_set(MG_LL_VERBOSE);
        mg_log_set(std::stoi(util::configFetch("ad028feb7dcae3ff3257d38044766bc0", "0")));
        mg_mgr_init(&g_mgr);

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
} // namespace core