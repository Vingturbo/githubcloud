#include "core.hpp"

namespace core
{
    mg_mgr g_mgr;
    void coreInit()
    {
        mg_log_set(MG_LL_VERBOSE);
        mg_mgr_init(&g_mgr);
    }
} // namespace core