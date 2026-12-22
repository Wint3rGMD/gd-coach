#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
using namespace geode::prelude;

static std::string coach() {
    return Mod::get()->getSettingValue<std::string>("coach");
}

static std::string tipFor(int percent) {
    std::string c = coach();
    int stage = percent < 30 ? 0 : percent < 80 ? 1 : 2;
    if (c == "The Mechanic") {
        const char* t[] = {"Early crash. Check your click timing.",
            "Practice mode this part, piece by piece.",
            "So close. Keep the same rhythm to the end."};
        return t[stage];
    }
    if (c == "Shopkeeper") {
        const char* t[] = {"Warm up first, no rush.",
            "Nice progress. Listen to the music for timing.",
            "Deep breath. Play the ending like any other part."};
        return t[stage];
    }
    const char* t[] = {"Already? Watch the first jumps!",
        "Not bad. Learn what killed you.",
        "DON'T choke now!"};
    return t[stage];
}

static void nextCoach() {
    std::string c = coach();
    std::string next = c == "Scratch" ? "The Mechanic"
        : c == "The Mechanic" ? "Shopkeeper" : "Scratch";
    Mod::get()->setSettingValue<std::string>("coach", next);
    Notification::create("Coach: " + next)->show();
}

static CCAction* fadeLater() {
    return CCSequence::create(
        CCDelayTime::create(2.f), CCFadeOut::create(0.5f), nullptr);
}

class $modify(CoachMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto button = CCMenuItemSpriteExtra::create(ButtonSprite::create("Coach"),
            this, menu_selector(CoachMenuLayer::onCoach));
        auto menu = CCMenu::createWithItem(button);
        menu->setPosition({45.f, CCDirector::get()->getWinSize().height / 2});
        this->addChild(menu);
        return true;
    }
    void onCoach(CCObject*) { nextCoach(); }
};

class $modify(CoachPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto button = CCMenuItemSpriteExtra::create(ButtonSprite::create("Coach"),
            this, menu_selector(CoachPauseLayer::onCoach));
        auto menu = CCMenu::createWithItem(button);
        menu->setPosition({45.f, 30.f});
        this->addChild(menu, 10);
    }
    void onCoach(CCObject*) { nextCoach(); }
};

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (object == m_anticheatSpike || !player->m_isDead) return;

        m_uiLayer->removeChildByID("coach-tip"_spr);
        m_uiLayer->removeChildByID("coach-face"_spr);
        auto size = CCDirector::get()->getWinSize();
        std::string text = coach() + ": " + tipFor(this->getCurrentPercentInt());

        auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        label->setPosition({size.width / 2 + 20.f, 30.f});
        label->limitLabelWidth(size.width - 120.f, 0.45f, 0.1f);
        label->setID("coach-tip"_spr);
        label->runAction(fadeLater());
        m_uiLayer->addChild(label);

        int portrait = Mod::get()->getSettingValue<int64_t>("portrait");
        auto frame = fmt::format("dialogIcon_{:03}.png", portrait);
        if (auto face = CCSprite::createWithSpriteFrameName(frame.c_str())) {
            face->setScale(0.45f);
            face->setPosition({35.f, 35.f});
            face->setID("coach-face"_spr);
            face->runAction(fadeLater());
            m_uiLayer->addChild(face);
        }
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        int portrait = Mod::get()->getSettingValue<int64_t>("portrait");
        auto line = DialogObject::create(coach(), "GG! You beat it. Ready for a harder one?",
            portrait, 1.f, false, ccColor3B{255, 200, 0});
        auto dialog = DialogLayer::create(line, 2);
        dialog->addToMainScene();
        dialog->animateInRandomSide();
    }
};
