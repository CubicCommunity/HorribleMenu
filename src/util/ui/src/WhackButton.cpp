#include "../WhackButton.hpp"

#include <hm.h>

#include <Util.h>

#include <rhatt/ui/anchor.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/sfx.hpp>
#include <rhatt/util/colors.hpp>

#include <cue/Util.hpp>

#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/ProgressBar.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

static std::unordered_map<uint8_t, ZStringView> const SEVERITIES = {
    { 1, "diffIcon_01_btn_001.png" },
    { 2, "diffIcon_02_btn_001.png" },
    { 3, "diffIcon_03_btn_001.png" },
    { 4, "diffIcon_04_btn_001.png" },
    { 5, "diffIcon_05_btn_001.png" },
    { 6, "diffIcon_07_btn_001.png" },
    { 7, "diffIcon_08_btn_001.png" },
    { 8, "diffIcon_06_btn_001.png" },
    { 9, "diffIcon_09_btn_001.png" },
    { 10, "diffIcon_10_btn_001.png" },
};

struct WhackButton::Impl final {
    uint8_t inputCount = 0;
    uint8_t inputTarget = SEVERITIES.size();

    float scale = cw::rng::get(0.875f, 0.625f);

    Button* button = nullptr;
    ProgressBar* countdown = nullptr;

    float totalTime = 5.0f * cw::rng::get(1.25f, 0.5f);
    float timeRemaining = totalTime;
    float timeDt = 0.0f;

    bool success = false;
    Callback callback = nullptr;

    constexpr auto getButtonColor(uint8_t diff) const noexcept {
        if (diff <= 3) return CircleBaseColor::Green;
        if (diff <= 7) return CircleBaseColor::Blue;

        return CircleBaseColor::DarkPurple;
    }
};

WhackButton::WhackButton() : m_impl(std::make_unique<Impl>()) {}
WhackButton::~WhackButton() = default;

void WhackButton::reload() {
    cue::resetNode(m_impl->button);

    auto diff = m_impl->inputTarget - m_impl->inputCount;

    m_impl->button = Button::createWithNode(
        CircleButtonSprite::createWithSpriteFrameName(
            SEVERITIES.at(diff).c_str(),
            1.0f,
            m_impl->getButtonColor(diff)
        ),
        [this](auto) {
            m_impl->inputCount += 1;
            cw::sfx::play(sfx::file::click);

            if (m_impl->inputCount >= m_impl->inputTarget) return setSuccess(true);
            reload();
        }
    );
    m_impl->button->setID("whackable-btn");
    m_impl->button->setScale(m_impl->scale * 0.75f);

    setContentSize(m_impl->button->getScaledContentSize());

    m_impl->button->setPosition(getScaledContentSize() / 2.0f);
    m_impl->button->setScale(0.0f);

    addChild(m_impl->button, 1);

    m_impl->button->runAction(CCEaseExponentialOut::create(CCScaleTo::create(0.25f, m_impl->scale)));
}

bool WhackButton::init() {
    m_impl->inputTarget = cw::rng::get<uint8_t>(SEVERITIES.size(), 3);

    if (!CCNode::init()) return false;

    setID("whack-btn"_spr);
    setAnchorPoint(cw::anchor::center);

    reload();

    m_impl->countdown = ProgressBar::create(ProgressBar::Style::Solid);
    m_impl->countdown->setID("countdown");
    m_impl->countdown->setScale(0.125f * m_impl->scale);
    m_impl->countdown->setAnchorPoint(cw::anchor::center);
    m_impl->countdown->setPosition({ getScaledContentWidth() / 2.0f, -3.75f - (2.0f * m_impl->scale) });
    m_impl->countdown->setFillColor(cw::colors::fadeColor(100.0f));

    m_impl->countdown->updateProgress(100.0f);

    addChild(m_impl->countdown, 9);

    cw::sfx::play(sfx::file::pop);

    scheduleUpdate();

    return true;
}

void WhackButton::setCallback(Callback&& cb) {
    m_impl->callback = std::move(cb);
}

void WhackButton::callAfterFeedback(float) {
    if (m_impl->callback) m_impl->callback(m_impl->success);
}

void WhackButton::setSuccess(bool v) {
    m_impl->success = v;

    unscheduleUpdate();

    cue::resetNode(m_impl->button);

    auto symbol = CCSprite::createWithSpriteFrameName(v ? "GJ_completesIcon_001.png" : "GJ_deleteIcon_001.png");
    symbol->setID("success-icon");
    symbol->setScale(0.0f);
    symbol->setPosition(getScaledContentSize() / 2.0f);

    addChild(symbol, 9);
    symbol->runAction(CCSequence::createWithTwoActions(CCEaseSineOut::create(CCScaleTo::create(0.0875f, m_impl->scale * 2.5f)), CCEaseSineOut::create(CCScaleTo::create(0.125f, m_impl->scale * 1.25f))));

    cw::sfx::play(v ? sfx::file::good : sfx::file::bad);
    scheduleOnce(schedule_selector(WhackButton::callAfterFeedback), 1.25f);
}

void WhackButton::update(float dt) {
    if (m_impl->timeRemaining <= 0.0f) return unscheduleUpdate();
    m_impl->timeRemaining -= dt;

    m_impl->timeDt += dt;
    if (m_impl->timeDt >= 0.5f) {
        cw::sfx::play(sfx::file::count);
        m_impl->timeDt = 0.0f;
    };

    if (m_impl->timeRemaining < 0.0f) m_impl->timeRemaining = 0.0f;
    float pct = (m_impl->timeRemaining / m_impl->totalTime) * 100.0f;

    if (m_impl->countdown) {
        m_impl->countdown->updateProgress(pct);
        m_impl->countdown->setFillColor(cw::colors::fadeColor(pct));
    };

    if (m_impl->timeRemaining <= 0.0f) {
        setSuccess(false);
        unscheduleUpdate();
    };
}

WhackButton* WhackButton::create() {
    auto ret = new WhackButton();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    };

    delete ret;
    return nullptr;
}