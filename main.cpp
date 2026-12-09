#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <algorithm>
#include <atomic>
#include <string>

using namespace geode::prelude;

namespace {
    constexpr int64_t kMinFPS = 15;
    constexpr int64_t kMaxFPS = 240;
    constexpr int64_t kStepFPS = 5;
    std::atomic<int64_t> g_targetFPS{60};

    int64_t clampFPS(int64_t fps) {
        return std::clamp(fps, kMinFPS, kMaxFPS);
    }

    void updateTargetFPS(int64_t fps) {
        fps = clampFPS(fps);
        g_targetFPS.store(fps, std::memory_order_relaxed);
        Mod::get()->setSettingValue<int64_t>("target-fps", fps);
        if (auto director = CCDirector::sharedDirector()) {
            director->setAnimationInterval(1.0 / static_cast<double>(fps));
        }
        log::info("FPS Controller target: {} FPS", fps);
    }
}

// Small in-game panel shared by the home screen and pause menu.
class FPSControllerPanel : public CCLayerColor {
public:
    static FPSControllerPanel* create() {
        auto ret = new FPSControllerPanel();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() {
        auto win = CCDirector::sharedDirector()->getWinSize();
        if (!CCLayerColor::initWithColor({0, 0, 0, 170}, win.width, win.height)) return false;

        auto panel = CCLayerColor::create({35, 42, 62, 255}, 270.f, 170.f);
        panel->setPosition((win.width - 270.f) / 2.f, (win.height - 170.f) / 2.f);
        this->addChild(panel);

        auto title = CCLabelBMFont::create("FPS CONTROLLER", "bigFont.fnt");
        title->setScale(0.55f);
        title->setPosition(135.f, 140.f);
        panel->addChild(title);

        m_valueLabel = CCLabelBMFont::create("60 FPS", "bigFont.fnt");
        m_valueLabel->setScale(0.8f);
        m_valueLabel->setPosition(135.f, 103.f);
        panel->addChild(m_valueLabel);

        auto menu = CCMenu::create();
        menu->setPosition(0, 0);
        panel->addChild(menu);

        auto minus = CCLabelBMFont::create("-5", "bigFont.fnt");
        auto plus = CCLabelBMFont::create("+5", "bigFont.fnt");
        auto close = CCLabelBMFont::create("CLOSE", "goldFont.fnt");
        minus->setScale(0.75f);
        plus->setScale(0.75f);
        close->setScale(0.65f);

        auto minusButton = CCMenuItemSpriteExtra::create(minus, this, menu_selector(FPSControllerPanel::onMinus));
        auto plusButton = CCMenuItemSpriteExtra::create(plus, this, menu_selector(FPSControllerPanel::onPlus));
        auto closeButton = CCMenuItemSpriteExtra::create(close, this, menu_selector(FPSControllerPanel::onClose));
        minusButton->setPosition(75.f, 62.f);
        plusButton->setPosition(195.f, 62.f);
        closeButton->setPosition(135.f, 25.f);
        menu->addChild(minusButton);
        menu->addChild(plusButton);
        menu->addChild(closeButton);

        refreshLabel();
        return true;
    }

private:
    CCLabelBMFont* m_valueLabel = nullptr;

    void refreshLabel() {
        auto text = std::to_string(g_targetFPS.load(std::memory_order_relaxed)) + " FPS";
        m_valueLabel->setString(text.c_str());
    }

    void onMinus(CCObject*) {
        updateTargetFPS(g_targetFPS.load(std::memory_order_relaxed) - kStepFPS);
        refreshLabel();
    }

    void onPlus(CCObject*) {
        updateTargetFPS(g_targetFPS.load(std::memory_order_relaxed) + kStepFPS);
        refreshLabel();
    }

    void onClose(CCObject*) {
        this->removeFromParentAndCleanup(true);
    }
};

class $modify(FPSControllerDirector, CCDirector) {
    void setAnimationInterval(double) {
        auto fps = clampFPS(g_targetFPS.load(std::memory_order_relaxed));
        CCDirector::setAnimationInterval(1.0 / static_cast<double>(fps));
    }
};

class $modify(FPSControllerMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto menu = this->getChildByID("bottom-menu");
        if (menu) {
            auto label = CCLabelBMFont::create("FPS", "goldFont.fnt");
            label->setScale(0.7f);
            auto button = CCMenuItemSpriteExtra::create(label, this, menu_selector(FPSControllerMenuLayer::onFPSButton));
            button->setID("fps-controller-home-button"_spr);
            menu->addChild(button);
            menu->updateLayout();
        } else {
            log::warn("FPS Controller: bottom-menu not found on MenuLayer");
        }
        return true;
    }

    void onFPSButton(CCObject*) {
        if (auto panel = FPSControllerPanel::create()) {
            this->addChild(panel, 999);
        }
    }
};

class $modify(FPSControllerPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto win = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition(CCPointZero);

        auto label = CCLabelBMFont::create("FPS", "goldFont.fnt");
        label->setScale(0.7f);
        auto button = CCMenuItemSpriteExtra::create(label, this, menu_selector(FPSControllerPauseLayer::onFPSButton));
        button->setID("fps-controller-pause-button"_spr);
        button->setPosition(win.width * 0.5f, win.height * 0.18f);
        menu->addChild(button);
        this->addChild(menu, 999);
    }

    void onFPSButton(CCObject*) {
        if (auto panel = FPSControllerPanel::create()) {
            this->addChild(panel, 1000);
        }
    }
};

$on_mod(Loaded) {
    auto savedFPS = Mod::get()->getSettingValue<int64_t>("target-fps");
    updateTargetFPS(savedFPS);
    listenForSettingChanges<int64_t>("target-fps", [](int64_t fps) {
        updateTargetFPS(fps);
    });
}
