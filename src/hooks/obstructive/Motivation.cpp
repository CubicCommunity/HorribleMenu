#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/sfx.hpp>

#include <cue/Util.hpp>

#include <Geode/modify/PlayLayer.hpp>

#include <Geode/binding/UILayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "motivation"

static auto const o = Option::create(THIS_ID)
                          ->setName("Motivational Quotes")
                          ->setDescription("You'll get motivational messages while playing! The motivator isn't in the best mood, though...\n<cl>created by Cheeseworks</c>")
                          ->setCategory(category::obstructive)
                          ->setSillyTier(SillyTier::Low)
                          ->autoRegister();

static constexpr auto g_msgs = std::to_array({
    "Surprised you haven't quit already.",
    "OW! I hit my knee on my desk.",
    "mrrp meow :3",
    "No, it wasn't lag, dummy.",
    "OwO what's this?",
    "*completes level*",
    "If you press Alt and F4 together, you can quit faster.",
    "Did you know? The first level was created in 2013!",
    "Keep going! I guess...",
    "ViPRiN wants to know your location.",
    "I love GD Cologne",
    "Did you know? The game was originally called Geometry Jump.",
    "Pro tip: Don't die.",
    "among us",
    "Enable Placebo",
    "You don't HAVE to beat this level today, or tomorrow.",
    "remember to touch grass",
    "Be Smart. Quit.",
    "This is just a game, don't take it too seriously.",
    "hi, i'm dad",
    "hi my name is firee",
    "gay.",
    "ob it",
    "if you can't beat this level you're noob",
    "yr'oue*",
    "The cake is a lie.",
    "Are you a real gamer?",
    "Record your rage, at least. It's funny.",
    "Stop bothering me.",
    "I think you could use an easier level.",
    "Did you know? The creator of Geometry Dash is Robert.",
    "you are **** map",
    "2.1 coming soon",
    "pancakes or waffles?",
    "Watch out for crashes.",
    "Take a deep breath. Shut down your device.",
    "You should try Soggy Mod.",
    "like and subscribe",
    "Is this Clubstep?",
    "Dude, just don't die.",
    "Jump! Jump! Jump!",
    "Don't forget to blink.",
    "it's time to drink water",
    "Remember to stretch your fingers.",
    "activa cam",
    "Don't die there.",
    "Who dies like that?",
    "1984",
    "Crazy? I was crazy once. They locked me in a room.",
    "Why would you jump there?!",
    "This is why we can't have nice things.",
    "Have you tried turning it off and on again?",
    "Maybe if you used Practice Mode...",
    "Did you know? You can change the color of your ship.",
    "Mega Hack v7 is out!",
    "Zoink who? ...nevermind",
    "Look at you! You're still playing! Oof...",
    "Remember to study.",
    "The weather is nice.",
    "No, please don't sing.",
    "i don't like this level",
    "bruh",
    "Still going, huh?",
    "Better luck next time.",
    "Don't give up now! Maybe you'll get 1% further.",
    "Delete Geometry Dash",
    "check steam",
    "How was your year with ChatGPT?",
    "What do you want?",
    "Can you do it? You tell me.",
    "Believe in yourself. I don't, but you should.",
    "You got this. Probably. I'm not sure.",
    "That wasn't a smart decision right there.",
    "How about a career in finance?",
    "Even I couldn't have died there.",
    "You know what to do.",
    "lord help me",
    "This is fine.",
    "Still at it, huh?",
    "Nothing beats a Jet2 holiday!",
    "Beats me...",
    "Have you ever made an omelette?",
    "GO!",
    "Have you made it past 67% yet?",
    "I think you could use some ASMR.",
    "You gotta chill...",
    "you're chopped",
    "and the crowd goes wild..!",
    "Come on, this can't be that hard...",
    "Put on some chill Lo-fi beats!",
    "BORING!",
    "Try Medium graphics... hehe",
});

class $modify(MotivationPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        log::trace("Preparing {} motivational messages", g_msgs.size());

        auto delay = cw::rng::get(10.0f, 3.0f);
        log::debug("Motivational message will show after {} seconds", delay);

        scheduleOnce(schedule_selector(MotivationPlayLayer::showMessage), delay);
    }

    void showMessage(float) {
        if (!m_hasCompletedLevel) {
            auto label = Label::create(g_msgs[cw::rng::get(g_msgs.size())], cw::font::big);
            label->setMaxWidth(getScaledContentWidth() - 12.5f);
            label->setAnchorPoint({ 0.5, 0 });
            label->setAlignment(Label::Alignment::Center);
            label->setPosition({ getScaledContentWidth() / 2.0f, -label->getScaledContentHeight() });

            auto action = CCSequence::create(
                CCEaseSineOut::create(CCMoveTo::create(0.375f, { label->getPositionX(), 12.5f })),
                CCDelayTime::create(5.0f),
                CCEaseSineIn::create(CCMoveTo::create(0.5f, { label->getPositionX(), -label->getScaledContentHeight() })),
                CCCallFuncN::create(this, callfuncN_selector(MotivationPlayLayer::scheduleNextMessage)),
                nullptr
            );

            m_uiLayer->addChild(label, CW_HIGHEST_Z);

            cw::sfx::play(sfx::file::good);
            label->runAction(action);
        };
    }

    void scheduleNextMessage(CCNode* sender) {
        cue::resetNode(sender);

        auto delay = cw::rng::get(15.0f, 5.0f);
        log::debug("Motivational message will show again after {} seconds", delay);

        scheduleOnce(schedule_selector(MotivationPlayLayer::showMessage), delay);
    }
};