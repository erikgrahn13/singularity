#include <clap/all.h>
#include <cstring>
#include PLUGIN_CLASS_HEADER
#include "singularity_clap.h"

static const clap_plugin_descriptor_t plugin_descriptor = {
    .clap_version = CLAP_VERSION,
    .id = "test123",
    .name = PLUGIN_NAME,
    .vendor = "Singularity",
    .url = "https://github.com/erikgrahn13/singularity",
    .manual_url = "https://github.com/erikgrahn13/singularity",
    .support_url = "https://github.com/erikgrahn13/singularity",
    .version = "1.0.0",
    .description = "Singularity plugins",
    .features = (const char*[]){
        CLAP_PLUGIN_FEATURE_AUDIO_EFFECT,
        CLAP_PLUGIN_FEATURE_STEREO,
        NULL
    }
};

static const clap_plugin_factory_t plugin_factory = {
    .get_plugin_count = [](const clap_plugin_factory *factory) -> uint32_t {
        return 1;
    },

    .get_plugin_descriptor = [](const clap_plugin_factory *factory, uint32_t index) -> const clap_plugin_descriptor_t* {
        return index == 0 ? &plugin_descriptor : nullptr;
    },

    .create_plugin = [](const clap_plugin_factory *factory, const clap_host_t *host, const char*pluginID) -> const clap_plugin_t * {
        if(!clap_version_is_compatible(host->clap_version) || strcmp(pluginID, plugin_descriptor.id)) {
            return nullptr;
        }

        auto plugin = new Clap<PLUGIN_CLASS>(factory->get_plugin_descriptor(factory, 0), *host);
        return plugin->clapPlugin();
    }
};

static bool clap_init(const char *plugin_path)
{
    return true;
}

static void clap_deinit(void)
{
   
}

const void *clap_get_factory(const char *factory_id)
{
    return strcmp(factory_id, CLAP_PLUGIN_FACTORY_ID) ? nullptr : &plugin_factory;
}

CLAP_EXPORT const clap_plugin_entry clap_entry = {
    .clap_version = CLAP_VERSION,
    .init = clap_init,
    .deinit = clap_deinit,
    .get_factory = clap_get_factory
};