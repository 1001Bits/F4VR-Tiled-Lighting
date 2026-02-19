#include "PCH.h"

#include "ConfigBase.h"
#include "ModBase.h"
#include "TiledLighting.h"

using namespace TiledLightingF4VR;
using namespace f4cf;

namespace
{
    class EmptyConfig : public ConfigBase
    {
    public:
        EmptyConfig() : ConfigBase("TiledLightingF4VR", "", 0) {}
        void load() override {}

    protected:
        void loadIniConfigInternal(const CSimpleIniA&) override {}
    };

    static EmptyConfig g_config;

    class TiledLightingMod : public ModBase
    {
    public:
        TiledLightingMod() :
            ModBase(Settings("TiledLightingF4VR", "1.0.0", &g_config, 64, true))
        {
        }

    protected:
        void onModLoaded(const F4SE::LoadInterface*) override
        {
            logger::info("TiledLightingF4VR loaded");
            TiledLightingFix::ApplyEarlyPatches();
        }

        void onGameLoaded() override
        {
            TiledLightingFix::ApplyGamePatches();
        }

        void onGameSessionLoaded() override {}
        void onFrameUpdate() override {}
    };
}

static TiledLightingMod g_tiledLightingMod;

extern "C" DLLEXPORT bool F4SEAPI F4SEPlugin_Query(const F4SE::QueryInterface* a_skse, F4SE::PluginInfo* a_info)
{
    g_mod = &g_tiledLightingMod;
    return g_mod->onF4SEPluginQuery(a_skse, a_info);
}

extern "C" DLLEXPORT bool F4SEAPI F4SEPlugin_Load(const F4SE::LoadInterface* a_f4se)
{
    return g_mod->onF4SEPluginLoad(a_f4se);
}
