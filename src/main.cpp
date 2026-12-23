#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <chrono>
using namespace geode::prelude;

static const char* NAMES[] = {"Scratch", "The Mechanic", "Shopkeeper"};
static const int FACES[] = {8, 37, 5};
static const char* INTROS[] = {"Me? Coach YOU? Fine. Don't waste my time.",
    "I like fixing things. Even your timing.",
    "Welcome! This advice is free, for once."};

static std::vector<float> s_presses, s_best, s_deaths;
static float s_reach = 0.f;
static std::string s_tip;
static int s_count = 0;
static bool s_noclip = false, s_speed = false;
static float s_game = 0.f, s_real = 0.f;
static std::chrono::steady_clock::time_point s_last;

static int coachIndex() {
    auto c = Mod::get()->getSettingValue<std::string>("coach");
    return c == NAMES[1] ? 1 : c == NAMES[2] ? 2 : 0;
}

static void say(std::string const& text, ccColor3B color = {255, 200, 0}) {
    int i = coachIndex();
    auto line = DialogObject::create(NAMES[i], text, FACES[i], 1.f, false, color);
    auto dialog = DialogLayer::create(line, 2);
    dialog->addToMainScene();
    dialog->animateInRandomSide();
}

static std::string reaction(int percent, int n) {
    int i = coachIndex();
    if (percent >= 90) {
        const char* t[] = {"NO WAY. That close?! Shake out your hands.",
            "Damn. Nearly perfect. Breathe out slowly before retrying.",
            "Oh, friend, so close! Sip some water and relax."};
        return t[i];
    }
    if (percent >= 70) {
        const char* t[] = {"Damn, that's tough. Unclench your jaw.",
            "Damn, that's tough. Loosen your grip a bit.",
            "Damn, that's tough. Take three slow breaths."};
        return t[i];
    }
    if (percent >= 35) {
        const char* t[] = {"Halfway-ish. Don't get cocky.",
            "Solid run. The machine is warming up.",
            "Nice progress, keep it up!"};
        return t[i];
    }
    const char* t[3][2] = {
        {"Already? Really?", "That was quick."},
        {"Early fault. Easy to fix.", "Let's check the start."},
        {"No worries, go again.", "Everyone trips early."}};
    return t[i][n % 2];
}

static std::string makeTip(PlayerObject* p, float x, int percent) {
    int n = ++s_count;
    int same = 0;
    for (float d : s_deaths) if (std::abs(d - x) < 60.f) same++;

    float mine = -1000.f;
    for (float v : s_presses) if (v <= x) mine = v;

    std::string advice;
    if (s_reach > x + 60.f && x - mine < 200.f) {
        float good = -1000.f;
        for (float v : s_best)
            if (std::abs(v - mine) < std::abs(good - mine)) good = v;
        float diff = mine - good;
        if (std::abs(diff) > 90.f) advice = "You clicked where you didn't on your best run. Hold back there.";
        else if (diff < -6.f) advice = "You clicked earlier than on your best run. Wait a tiny bit longer.";
        else if (diff > 6.f) advice = "You clicked later than on your best run. Go a tiny bit sooner.";
        else advice = "That click matched your best run, so check the one after it.";
    } else if (p->m_isShip) advice = n % 2 ? "Ship: use short taps and stay near the middle." : "Ship: start turning before the gap, not inside it.";
    else if (p->m_isDart) advice = n % 2 ? "Wave: keep an even tapping rhythm." : "Wave: aim for the center of the gap.";
    else if (p->m_isBall) advice = "Ball: look where you'll land before you switch.";
    else if (p->m_isBird) advice = "UFO: space your taps and don't panic click.";
    else if (p->m_isRobot) advice = "Robot: how long you hold sets your height.";
    else if (p->m_isSpider) advice = "Spider: it's instant, so click once you're past the danger.";
    else if (p->m_isSwing) advice = "Swing: tap early, it takes a moment to turn around.";
    else advice = n % 2 ? "Cube: listen for the beat your click lands on." : "Cube: watch the spot you take off from.";

    std::string memory = same > 2
        ? fmt::format("That's {} deaths around {}%. ", same, percent)
        : fmt::format("Died at {}%. ", percent);
    return reaction(percent, n) + " " + memory + advice;
}

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (down && button == 1 && isPlayer1 && PlayLayer::get() && m_player1)
            s_presses.push_back(m_player1->getPositionX());
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
    void update(float dt) {
        if (PlayLayer::get()) {
            auto now = std::chrono::steady_clock::now();
            float real = std::chrono::duration<float>(now - s_last).count();
            s_last = now;
            if (std::abs(CCDirector::get()->getScheduler()->getTimeScale() - 1.f) > 0.01f)
                s_speed = true;
            if (real < 0.25f) { s_real += real; s_game += dt; }
            if (s_real > 3.f) {
                float ratio = s_game / s_real;
                if (ratio > 1.1f || ratio < 0.8f) s_speed = true;
                s_real = s_game = 0.f;
            }
        }
        GJBaseGameLayer::update(dt);
    }
};

class $modify(PlayLayer) {
    struct Fields { bool counted = false; };

    static void onModify(auto& self) {
        (void)self.setHookPriorityPre("PlayLayer::destroyPlayer", Priority::First);
    }
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        s_presses.clear(); s_best.clear(); s_deaths.clear();
        s_reach = 0.f; s_tip.clear();
        s_noclip = s_speed = false;
        s_real = s_game = 0.f;
        return PlayLayer::init(level, dontCreateObjects);
    }
    void resetLevel() {
        s_presses.clear();
        s_noclip = s_speed = false;
        s_real = s_game = 0.f;
        m_fields->counted = false;
        PlayLayer::resetLevel();
    }
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (object == m_anticheatSpike) return;
        if (!player->m_isDead) { s_noclip = true; return; }
        if (m_fields->counted) return;
        m_fields->counted = true;
        float x = player->getPositionX();
        s_deaths.push_back(x);
        s_tip = makeTip(player, x, this->getCurrentPercentInt());
        if (x > s_reach) { s_reach = x; s_best = s_presses; }
    }
    void levelComplete() {
        PlayLayer::levelComplete();
        if (!s_noclip && !s_speed) {
            say("GG! You beat it. Ready for a harder one?");
            return;
        }
        const char* t[] = {"Seriously? {}? That one doesn't count.",
            "I can hear it: {}. I'm disappointed.",
            "Oh... {}? I expected better, friend."};
        std::string hack = s_noclip ? "noclip" : "speedhack";
        say(fmt::format(fmt::runtime(t[coachIndex()]), hack), {255, 80, 80});
    }
};

class CoachPicker : public Popup {
    CCLabelBMFont* m_text = nullptr;

    void show_(int i) {
        m_text->setString(fmt::format("{}: {}", NAMES[i], INTROS[i]).c_str());
        m_text->limitLabelWidth(320.f, 0.45f, 0.1f);
    }
    bool init() {
        if (!Popup::init(360.f, 220.f)) return false;
        this->setTitle("Choose Your Coach");
        m_text = CCLabelBMFont::create("", "bigFont.fnt");
        m_text->setPosition({180.f, 165.f});
        m_mainLayer->addChild(m_text);
        for (int i = 0; i < 3; i++) {
            auto face = CCSprite::create(fmt::format("dialogIcon_{:03}.png", FACES[i]).c_str());
            face->setScale(70.f / face->getContentSize().height);
            auto item = CCMenuItemSpriteExtra::create(face, this,
                menu_selector(CoachPicker::onPick));
            item->setTag(i);
            item->setPosition({80.f + i * 100.f, 105.f});
            m_buttonMenu->addChild(item);
            auto name = CCLabelBMFont::create(NAMES[i], "goldFont.fnt");
            name->setPosition({80.f + i * 100.f, 55.f});
            name->limitLabelWidth(90.f, 0.55f, 0.1f);
            m_mainLayer->addChild(name);
        }
        auto done = CCMenuItemSpriteExtra::create(ButtonSprite::create("Choose Coach"),
            this, menu_selector(CoachPicker::onClose));
        done->setPosition({180.f, 25.f});
        m_buttonMenu->addChild(done);
        show_(coachIndex());
        return true;
    }
    void onPick(CCObject* sender) {
        int i = sender->getTag();
        Mod::get()->setSettingValue<std::string>("coach", NAMES[i]);
        show_(i);
    }
public:
    static CoachPicker* create() {
        auto ret = new CoachPicker();
        if (ret->init()) { ret->autorelease(); return ret; }
        delete ret;
        return nullptr;
    }
};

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
    void onCoach(CCObject*) { CoachPicker::create()->show(); }
};

class $modify(CoachPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto button = CCMenuItemSpriteExtra::create(ButtonSprite::create("Tip"),
            this, menu_selector(CoachPauseLayer::onTip));
        auto menu = CCMenu::createWithItem(button);
        menu->setPosition({45.f, 30.f});
        this->addChild(menu, 10);
    }
    void onTip(CCObject*) {
        say(s_tip.empty() ? "Die once, then ask me." : s_tip);
    }
};
