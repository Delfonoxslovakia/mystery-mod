#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <random>
#include <vector>
#include <string>
#include <filesystem>
#include <algorithm>

using namespace geode::prelude;

class MysteryLayer : public CCLayerColor {
protected:
    FMOD::Sound* m_sound = nullptr;
    FMOD::Channel* m_channel = nullptr;
    CCMenuItemSpriteExtra* m_closeBtn = nullptr;
    bool m_closing = false;

    bool init() override {
        if (!CCLayerColor::initWithColor({ 0, 0, 0, 255 })) {
            return false;
        }

        this->setTouchEnabled(true);

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        showRandomImage(winSize);

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        menu->setTouchPriority(kCCMenuHandlerPriority - 2);
        this->addChild(menu);

        auto closeSprite = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        m_closeBtn = CCMenuItemSpriteExtra::create(
            closeSprite,
            this,
            menu_selector(MysteryLayer::onCloseClick)
        );
        m_closeBtn->setPosition({ winSize.width - 25.f, winSize.height - 25.f });
        menu->addChild(m_closeBtn);

        playRandomSound();

        return true;
    }

    void onEnter() override {
        CCLayerColor::onEnter();
        this->scheduleUpdate();
    }

    void onExit() override {
        this->unscheduleUpdate();
        stopSound();
        CCLayerColor::onExit();
    }

    void registerWithTouchDispatcher() override {
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(
            this,
            kCCMenuHandlerPriority - 1,
            true
        );
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (m_closeBtn && m_closeBtn->isVisible()) {
            CCPoint localPos = m_closeBtn->getParent()->convertTouchToNodeSpace(touch);
            if (m_closeBtn->boundingBox().containsPoint(localPos)) {
                return false;
            }
        }
        return true;
    }

    void showRandomImage(const CCSize& winSize) {
        auto resDir = Mod::get()->getResourcesDir();
        std::filesystem::path dirPath(resDir.c_str());
        std::vector<std::string> pngPaths;

        std::error_code ec;
        if (std::filesystem::exists(dirPath, ec)) {
            for (const auto& entry : std::filesystem::directory_iterator(dirPath, ec)) {
                if (entry.path().extension() == ".png") {
                    pngPaths.push_back(entry.path().string());
                }
            }
        }

        if (!pngPaths.empty()) {
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<size_t> dis(0, pngPaths.size() - 1);
            const std::string& chosenPng = pngPaths[dis(gen)];

            auto sprite = CCSprite::create(chosenPng.c_str());
            if (sprite) {
                float maxW = winSize.width * 0.75f;
                float maxH = winSize.height * 0.75f;
                auto size = sprite->getContentSize();
                if (size.width > 0.f && size.height > 0.f) {
                    float scale = std::min(maxW / size.width, maxH / size.height);
                    sprite->setScale(scale);
                }
                sprite->setPosition(winSize / 2);
                this->addChild(sprite);
                return;
            }
        }

        auto fallback = CCLabelBMFont::create("???", "bigFont.fnt");
        fallback->setColor({ 255, 255, 255 });
        fallback->setScale(2.0f);
        fallback->setPosition(winSize / 2);
        this->addChild(fallback);
    }

    void playRandomSound() {
        auto resDir = Mod::get()->getResourcesDir();
        std::filesystem::path dirPath(resDir.c_str());
        std::vector<std::string> mp3Paths;

        std::error_code ec;
        if (std::filesystem::exists(dirPath, ec)) {
            for (const auto& entry : std::filesystem::directory_iterator(dirPath, ec)) {
                if (entry.path().extension() == ".mp3") {
                    mp3Paths.push_back(entry.path().string());
                }
            }
        }

        if (mp3Paths.empty()) {
            return;
        }

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<size_t> dis(0, mp3Paths.size() - 1);
        const std::string& chosenPath = mp3Paths[dis(gen)];

        auto engine = FMODAudioEngine::sharedEngine();
        auto system = engine ? engine->m_system : nullptr;
        if (!system) {
            return;
        }

        if (system->createSound(chosenPath.c_str(), FMOD_DEFAULT, nullptr, &m_sound) == FMOD_OK && m_sound) {
            if (system->playSound(m_sound, nullptr, false, &m_channel) == FMOD_OK && m_channel) {
                m_channel->setVolume(engine->m_sfxVolume);
            }
        }
    }

    void stopSound() {
        if (m_channel) {
            m_channel->stop();
            m_channel = nullptr;
        }
        if (m_sound) {
            m_sound->release();
            m_sound = nullptr;
        }
    }

    void update(float dt) override {
        if (m_closing) {
            return;
        }

        if (m_channel) {
            bool isPlaying = false;
            FMOD_RESULT res = m_channel->isPlaying(&isPlaying);
            if (res != FMOD_OK || !isPlaying) {
                closeLayer();
            }
        }
    }

    void onCloseClick(CCObject*) {
        closeLayer();
    }

    void closeLayer() {
        if (m_closing) {
            return;
        }
        m_closing = true;
        this->unscheduleUpdate();
        stopSound();
        this->removeFromParentAndCleanup(true);
    }

public:
    static MysteryLayer* create() {
        auto ret = new MysteryLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto qLabel = CCLabelBMFont::create("?", "bigFont.fnt");
        auto buttonSprite = CircleButtonSprite::create(
            qLabel,
            CircleBaseColor::Green,
            CircleBaseSize::MediumAlt
        );

        auto myButton = CCMenuItemSpriteExtra::create(
            buttonSprite,
            this,
            menu_selector(MyMenuLayer::onMysteryButton)
        );

        auto menu = this->getChildByID("bottom-menu");
        if (menu) {
            menu->addChild(myButton);
            myButton->setID("mystery-button"_spr);
            menu->updateLayout();
        }

        return true;
    }

    void onMysteryButton(CCObject*) {
        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (scene) {
            auto layer = MysteryLayer::create();
            layer->setZOrder(500);
            scene->addChild(layer);
        }
    }
};