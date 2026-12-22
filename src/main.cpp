#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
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

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (object == m_anticheatSpike || !player->m_isDead) return;

        m_uiLayer->removeChildByID("coach-tip"_spr);
        int percent = this->getCurrentPercentInt();
        std::string text = coach() + ": " + tipFor(percent);
        auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        auto size = CCDirector::get()->getWinSize();
        label->setPosition({size.width / 2, 30.f});
        label->limitLabelWidth(size.width - 40.f, 0.45f, 0.1f);
        label->setID("coach-tip"_spr);
        label->runAction(CCSequence::create(
            CCDelayTime::create(2.f), CCFadeOut::create(0.5f), nullptr));
        m_uiLayer->addChild(label);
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
