#include "plugin.hpp"
#include "util.hpp"
#include <filesystem>

std::map<std::string, std::vector<hookFuncData>> hooks;
struct hookLoadData
{
    plugin::GInit hook_ptr;
    uint32_t loadSort;
};
std::vector<hookLoadData> hookLoadList;

namespace plugin
{
    void autoLoadBinPlugin()
    {
        std::string PLUGIN_EXT = D_PLUGIN_EXT;
        if (config::has("a4b4f6570652ea8d30432c450a231918"))
        {
            PLUGIN_EXT = util::resolve_value(config::get("a4b4f6570652ea8d30432c450a231918"));
        }
        std::filesystem::path pluginDir = util::ghcd_user_dir / "plugins";
        if (!std::filesystem::is_directory(pluginDir))
            return;
        for (const auto &tmp : std::filesystem::directory_iterator(pluginDir))
        {
            if (tmp.is_regular_file() && tmp.path().extension() == PLUGIN_EXT)
            {
                hookLoadData fn;
                dynlib_t handler = dl_open(tmp.path().c_str(), RTLD_NOW | RTLD_LOCAL);
                void *sortSym = dl_sym(handler, "loadSortNum");
                fn.loadSort = sortSym ? *((uint32_t *)sortSym) : 256;
                fn.hook_ptr = (GInit)dl_sym(handler, "GHCD_PluginInit");
                hookLoadList.push_back(fn);
            }
        }

        std::sort(hookLoadList.begin(), hookLoadList.end(),
                  [](hookLoadData a, hookLoadData b) { return (a.loadSort < b.loadSort); });

        for (size_t i = 0; i < hookLoadList.size(); i++)
        {
            GHCD_PluginInitFuncPtr InitFuncPtr;
            (hookLoadList[i].hook_ptr)(InitFuncPtr);
        }
    }
    extern "C"
    {
        void loadBinPlugin(const char *pluginFileName)
        {
            GInit Init = (GInit)dl_sym(dl_open(pluginFileName, RTLD_NOW | RTLD_LOCAL), "GHCD_PluginInit");
            GHCD_PluginInitFuncPtr InitFuncPtr;
            Init(InitFuncPtr);
        }
        void hook(const char *hook_name)
        {
            if (hooks.find(hook_name) != hooks.end())
            {
                for (size_t i = 0; i < hooks[hook_name].size(); i++)
                {
                    hooks[hook_name][i].hook_ptr(hook_name, hooks[hook_name][i].user_data, nullptr);
                }
            }
        }
        void regHook(const char *hook_name, hookFunc fun, const char *user_data)
        {
            hookFuncData data;
            data.hook_ptr = fun;
            data.user_data = user_data;
            hooks[hook_name].push_back(data);
        }
    }
} // namespace plugin