#include "plugin.hpp"
Plugin* pluginInstance;

// Until version 2.6.5 the plugin ID was "JingleEngleFractal". Rack keeps user
// presets in <user folder>/presets/<plugin ID>/<module ID>, so carry any old
// presets across once, the first time the renamed plugin loads.
static void carryOverOldPresets() {
#ifndef FRACTAL_HEADLESS_TEST
    try {
        const std::string oldDir=asset::user("presets/JingleEngleFractal/FractalXY");
        const std::string newDir=asset::user("presets/Fractolian/FractalXY");
        if(!system::isDirectory(oldDir)||system::exists(newDir))return;
        system::createDirectories(newDir);
        for(const std::string& path:system::getEntries(oldDir))
            system::copy(path,system::join(newDir,system::getFilename(path)));
    }catch(...) {}
#endif
}

void init(Plugin* p) {
    pluginInstance=p;
    carryOverOldPresets();
    p->addModel(modelFractalXY);
}
