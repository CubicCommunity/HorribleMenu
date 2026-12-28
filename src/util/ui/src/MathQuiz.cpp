#include "../MathQuiz.hpp"

#include <numbers>

#include <hm.h>

#include <Util.h>

#include <util/Themes.hpp>

#include <rhatt/ui/anchor.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/sfx.hpp>
#include <rhatt/util/colors.hpp>

#include <asp/iter/collectors/SmallVec.hpp>

#include <Geode/ui/ProgressBar.hpp>

#include <Geode/cocos/draw_nodes/CCDrawNode.h>

#include <Geode/binding/ButtonSprite.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

struct MathQuiz::Impl final {
    Richard* richard = nullptr;

    uint8_t numFirst = 0;
    uint8_t numSecond = 0;

    MathOperation operation = MathOperation::Addition;

    int8_t correctAnswer = 0;
    asp::SmallVec<int8_t, 4> answers;  // 4 answer options

    ProgressBar* countdown = nullptr;
    CCMenu* answerMenu = nullptr;
    CCDrawNode* drawNode = nullptr;

    float totalTime = 10.0f;
    float timeRemaining = totalTime;
    float timeDt = 0.0f;

    bool correct = false;
    Callback callback = nullptr;
};

MathQuiz::MathQuiz() : m_impl(std::make_unique<Impl>()) {}
MathQuiz::~MathQuiz() = default;

bool MathQuiz::init() {
    auto const theme = Mod::get()->getSettingValue<std::string>("theme");

    if (!CCBlockLayer::init()) return false;

    setID("math-quiz"_spr);
    setKeypadEnabled(false);
    setKeyboardEnabled(false);

    m_impl->operation = static_cast<MathOperation>(cw::rng::get(3));

    auto const winSize = CCDirector::sharedDirector()->getWinSize();

    // Create problem label
    std::string problemText;

    // geometry dash
    if (m_impl->operation == MathOperation::Geometry) {
        problemText = "How many sides does this shape have?";

        auto sides = cw::rng::get<uint8_t>(10, 3);
        m_impl->correctAnswer = sides;

        // draw node and polygon points
        m_impl->drawNode = CCDrawNode::create();
        m_impl->drawNode->setID("polygon");

        auto radius = std::min(winSize.width, winSize.height) / 8.0f;
        auto centerX = winSize.width / 2.0f - 160.0f;
        auto centerY = winSize.height / 2.0f;

        std::vector<CCPoint> polyPoints;
        polyPoints.reserve(sides);

        constexpr auto PI = std::numbers::pi * 2.0;
        auto theta = PI / sides;

        for (int i = 0; i < sides; ++i) {
            auto angle = theta * i - PI / 2.0f;  // start at top

            auto x = radius * cosf(angle);
            auto y = radius * sinf(angle);

            polyPoints.push_back({ x, y });
        };

        // draw the polygon in local coords with drawNode placed at center
        m_impl->drawNode->setPosition({ centerX, centerY });
        m_impl->drawNode->clear();

        ccColor4F const fillColor = { 0.85f, 0.65f, 0.15f, 1.0f };
        ccColor4F const borderColor = { 0.05f, 0.05f, 0.05f, 1.0f };

        if (m_impl->drawNode->drawPolygon(polyPoints.data(), static_cast<unsigned int>(polyPoints.size()), fillColor, 2.0f, borderColor)) addChild(m_impl->drawNode, 99);
    } else {
        m_impl->numFirst = cw::rng::get(11);
        m_impl->numSecond = cw::rng::get(11);

        std::string operation;
        switch (m_impl->operation) {
            default: [[fallthrough]];

            case MathOperation::Addition:
                operation = "+";
                break;

            case MathOperation::Subtraction:
                operation = "-";
                break;

            case MathOperation::Multiplication:
                operation = "x";
                break;
        };

        switch (m_impl->operation) {
            default: [[fallthrough]];

            case MathOperation::Addition:
                m_impl->correctAnswer = m_impl->numFirst + m_impl->numSecond;
                break;

            case MathOperation::Subtraction:
                m_impl->correctAnswer = m_impl->numFirst - m_impl->numSecond;
                break;

            case MathOperation::Multiplication:
                m_impl->correctAnswer = m_impl->numFirst * m_impl->numSecond;
                break;
        };

        problemText = fmt::format("{} {} {}", m_impl->numFirst, operation, m_impl->numSecond);

        auto equalsLabel = Label::create("= ?", cw::font::gold);
        equalsLabel->setID("equals-label");
        equalsLabel->setMaxWidth(getScaledContentWidth() - 1.25f);
        equalsLabel->setAlignment(Label::Alignment::Center);
        equalsLabel->setPosition({ winSize.width / 2.0f, winSize.height - 100.0f });

        addChild(equalsLabel);
    };

    // reuse winSize declared above
    auto problemLabel = Label::create(std::move(problemText), cw::font::big);
    problemLabel->setID("problem-label");
    problemLabel->setMaxWidth(getScaledContentWidth() - 1.25f);
    problemLabel->setAlignment(Label::Alignment::Center);
    problemLabel->setPosition({ winSize.width / 2.0f, winSize.height - 60.0f });
    problemLabel->setScale(m_impl->operation == MathOperation::Geometry ? 0.5f : 0.925f);

    addChild(problemLabel, 1);

    // i hope i did this right cheese, u added this progress bar thing
    m_impl->countdown = ProgressBar::create();
    m_impl->countdown->setID("countdown");
    m_impl->countdown->setStyle(ProgressBar::Style::Solid);
    m_impl->countdown->setAnchorPoint(cw::anchor::center);
    m_impl->countdown->setPosition({ winSize.width / 2.0f, winSize.height - 20.0f });
    m_impl->countdown->setFillColor(cw::colors::fadeColor(100.0f));

    m_impl->countdown->updateProgress(100.0f);

    addChild(m_impl->countdown, 9);

    m_impl->timeRemaining = m_impl->totalTime = 10.0f;
    m_impl->countdown->updateProgress(100.0f);

    m_impl->answers.push_back(m_impl->correctAnswer);

    // Add 3 wrong answers
    if (m_impl->operation == MathOperation::Geometry) {
        while (m_impl->answers.size() < 4) {
            int wrongAnswer = cw::rng::get(10, 3);
            if (wrongAnswer != m_impl->correctAnswer && !hasAnswer(wrongAnswer)) m_impl->answers.push_back(wrongAnswer);
        };
    } else {
        while (m_impl->answers.size() < 4) {
            int wrongAnswer = m_impl->correctAnswer + cw::rng::get(10, -5);
            if (wrongAnswer != m_impl->correctAnswer && !hasAnswer(wrongAnswer)) m_impl->answers.push_back(wrongAnswer);
        };
    };

    cw::rng::internal::shuffle(m_impl->answers);

    // richard floating lol
    if (auto richard = Richard::create()) {
        m_impl->richard = richard;
        m_impl->richard->setID("richard");
        m_impl->richard->setAnchorPoint({ 1, 0.5 });
        m_impl->richard->setScale(0.625f);
        m_impl->richard->setPosition({ winSize.width - 36.0f, winSize.height / 2.0f });

        addChild(m_impl->richard, 99);

        auto moveUp = CCMoveBy::create(1.0f, { 0.0f, 8.0f });
        auto moveDown = CCMoveBy::create(1.0f, { 0.0f, -8.0f });

        auto seq = CCSequence::createWithTwoActions(moveUp, moveDown);

        m_impl->richard->runAction(CCRepeatForever::create(seq));
    };

    auto answerMenuLayout = RowLayout::create()
                                ->setGap(2.5f)
                                ->setGrowCrossAxis(true);

    m_impl->answerMenu = CCMenu::create();
    m_impl->answerMenu->setID("answer-menu");
    m_impl->answerMenu->setContentSize({ 220.0f, 75.0f });
    m_impl->answerMenu->setPosition({ winSize.width / 2.0f, (winSize.height / 2.0f) - 20.0f });
    m_impl->answerMenu->setLayout(answerMenuLayout);

    for (int i = 0; i < m_impl->answers.size(); i++) {
        auto answerBtn = Button::createWithNode(
            ButtonSprite::create(
                fmt::format("{}", m_impl->answers[i]).c_str(),
                80.0f,
                true,
                cw::font::big,
                themes::getButtonSquareSprite(theme),
                0,
                0.825f
            ),
            [this, selectedAnswer = m_impl->answers[i]](auto) {
                unscheduleUpdate();

                auto correct = (selectedAnswer == m_impl->correctAnswer);

                if (m_impl->answerMenu) m_impl->answerMenu->removeFromParentAndCleanup(true);
                if (m_impl->drawNode) m_impl->drawNode->removeFromParentAndCleanup(true);

                auto const winSize = CCDirector::sharedDirector()->getWinSize();

                auto feedbackLabel = Label::create(correct ? "Correct!" : "Incorrect!", cw::font::gold);
                feedbackLabel->setID("feedback-label");
                feedbackLabel->setScale(0.125f);
                feedbackLabel->setColor(correct ? cw::colors::green : cw::colors::red);
                feedbackLabel->setAnchorPoint(cw::anchor::center);
                feedbackLabel->setAlignment(Label::Alignment::Center);
                feedbackLabel->setPosition(winSize / 2.0f);

                addChild(feedbackLabel, 9);

                // Small scale animation, delay, then call close
                feedbackLabel->runAction(CCSequence::create(CCEaseSineOut::create(CCScaleTo::create(0.125f, 1.25f)), CCEaseSineOut::create(CCScaleTo::create(0.0875f, 1.0f)), CCDelayTime::create(0.75f), CCCallFuncN::create(this, callfuncN_selector(MathQuiz::callAfterFeedback)), nullptr));

                setCorrect(correct);
            }
        );
        m_impl->answerMenu->addChild(answerBtn);
    };

    addChild(m_impl->answerMenu);
    m_impl->answerMenu->updateLayout(true);

    scheduleUpdate();

    cw::sfx::play(sfx::file::pop);

    return true;
}

void MathQuiz::setCallback(Callback&& cb) {
    m_impl->callback = std::move(cb);
}

void MathQuiz::setCorrect(bool v) {
    m_impl->correct = v;
    cw::sfx::play(v ? sfx::file::good : sfx::file::bad);
}

bool MathQuiz::hasAnswer(int answer) const noexcept {
    for (auto const& a : m_impl->answers) {
        if (a == answer) return true;
    };

    return false;
}

void MathQuiz::callAfterFeedback(CCNode*) {
    if (m_impl->callback) m_impl->callback(m_impl->correct);
    unscheduleAllSelectors();
}

void MathQuiz::update(float dt) {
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
        // automatic incorrect
        setCorrect(false);

        auto const winSize = CCDirector::sharedDirector()->getWinSize();

        if (m_impl->answerMenu) m_impl->answerMenu->removeFromParentAndCleanup(true);

        auto feedbackLabel = Label::create("Time's Up!", cw::font::gold);
        feedbackLabel->setID("feedback-label");
        feedbackLabel->setColor(cw::colors::red);
        feedbackLabel->setAnchorPoint(cw::anchor::center);
        feedbackLabel->setAlignment(Label::Alignment::Center);
        feedbackLabel->setPosition(winSize / 2.0f);
        feedbackLabel->setScale(0.1f);

        addChild(feedbackLabel, 999);

        auto seq = CCSequence::create(
            CCScaleTo::create(0.0875f, 1.25f),
            CCScaleTo::create(0.125f, 1.0f),
            CCDelayTime::create(0.75f),
            CCCallFuncN::create(this, callfuncN_selector(MathQuiz::callAfterFeedback)),
            nullptr
        );

        feedbackLabel->runAction(seq);
        unscheduleUpdate();
    };
}

MathQuiz* MathQuiz::create() {
    auto ret = new MathQuiz();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    };

    delete ret;
    return nullptr;
}

bool Richard::init() {
    if (!CCNode::init()) return false;

    // 2% chance it becomes the yellow one
    auto isSpriteSecret = cw::rng::fast() <= 2;

    auto sprite = CCSprite::createWithSpriteFrameName(isSpriteSecret ? themes::getIconSprite(themes::icons::TheYellowOne) : "diffIcon_02_btn_001.png");
    sprite->setID("richard");
    sprite->setScale(isSpriteSecret ? 7.5f : 5.0f);
    sprite->setAnchorPoint(cw::anchor::center);

    setContentSize(sprite->getScaledContentSize());

    sprite->setPosition(getScaledContentSize() / 2.0f);

    addChild(sprite);

    return true;
}

Richard* Richard::create() {
    auto ret = new Richard();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    };

    delete ret;
    return nullptr;
}