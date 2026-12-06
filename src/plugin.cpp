#include "plugin.hpp"
Plugin* pluginInstance;

// Fractolian's plugin ID was "JingleEngleFractal" until 2.6.4 and "Fractolian"
// in 2.6.5; from 2.7.0 it is "JingleEngle". Rack keeps user presets in
// <user folder>/presets/<plugin ID>/<module ID>, so the first time the renamed
// plugin loads, copy presets across from the old folders. Nothing is
// overwritten and the old folders are left in place.
static void carryOverOldPresets() {
#ifndef FRACTAL_HEADLESS_TEST
    try {
        const std::string newDir=asset::user("presets/JingleEngle/FractalXY");
        if(system::exists(newDir))return;
        bool made=false;
        for(const char* oldId:{"Fractolian","JingleEngleFractal"}) {
            const std::string oldDir=asset::user(std::string("presets/")+oldId+"/FractalXY");
            if(!system::isDirectory(oldDir))continue;
            if(!made) {system::createDirectories(newDir);made=true;}
            for(const std::string& path:system::getEntries(oldDir)) {
                const std::string target=system::join(newDir,system::getFilename(path));
                if(!system::exists(target))system::copy(path,target);
            }
        }
    }catch(...) {}
#endif
}

void init(Plugin* p) {
    pluginInstance=p;
    carryOverOldPresets();
    p->addModel(modelFractalXY);
}
