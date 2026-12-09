#include <Geode/Geode.hpp>
#include <algorithm>
#include <Geode/modify/CCDirector.hpp>

using namespace geode::prelude;

namespace {
    constexpr int64_t MIN_FPS = 15;
    constexpr int64_t MAX_FPS = 240;

    int64_t clampFPS(int64_t fps) {
        return std::clamp(fps, MIN_FPS, MAX_FPS);
    }

    void applyRequestedFPS(int64_t fps) {
        fps = clampFPS(fps);

        // Cocos2d's animation interval is the requested frame duration.
        // Android's compositor / display refresh policy may still impose a lower ceiling.
        auto director = CCDirector::sharedDirector();
        if (director) {
            director->setAnimationInterval(1.0 / static_cast<double>(fps));
        }

        log::info("FPS Controller: requested {} FPS ({} ms/frame)",
            fps, 1000.0 / static_cast<double>(fps));
    }
}

$on_mod(Loaded) {
    // Apply the saved value when the mod loads.
    applyRequestedFPS(Mod::get()->getSettingValue<int64_t>("target-fps"));

    // Apply changes immediately when the slider is moved.
    listenForSettingChanges<int64_t>("target-fps", [](int64_t fps) {
        applyRequestedFPS(fps);
    });
}
