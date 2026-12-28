#include "../RandomAd.hpp"

#include <hm.h>

#include <Util.h>

#include <util/Macros.h>
#include <util/Themes.hpp>
#include <util/Jumpscares.hpp>

#include <rhatt/ui/anchor.hpp>

#include <rhatt/ui/nodes/WebSprite.hpp>

#include <rhatt/util/sfx.hpp>

#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/ButtonSprite.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

bool RandomAd::init() {
    auto const theme = Mod::get()->getSettingValue<std::string>("theme");

    if (!Popup::init(375.0f, 250.0f, themes::getBackgroundSprite(theme))) return false;

    setID("ad"_spr);
    setTitle("Sponsored");
    setCloseButtonSpr(themes::createThemeCircleSprite(themes::getCircleBaseColor(theme)));

    auto label = Label::create("Check out this cool level we found!", cw::font::chat);
    label->setID("message");
    label->setAlignment(Label::Alignment::Center);
    label->setPosition({ m_mainLayer->getScaledContentWidth() / 2.0f, m_mainLayer->getScaledContentHeight() - 37.5f });
    label->setAnchorPoint(cw::anchor::center);

    m_mainLayer->addChild(label);

    // featured project thumbnail
    auto projThumb = cw::WebSprite::create({ 228.0f, 128.0f }, true);
    projThumb->setID("thumbnail");
    projThumb->setPosition({ m_mainLayer->getScaledContentWidth() / 2.0f, 110.0f });

    std::string url = "https://api.cubicstudios.xyz/breakeode/v1/fetch/random-thumbnail";
    if (mods::isImagePlus()) url = fmt::format("{}?webp=1", url);

    projThumb->load(std::move(url), nullptr);

    m_mainLayer->addChild(projThumb);

    auto playBtnLoading = LoadingSpinner::create(37.5f);
    playBtnLoading->setID("loading-circle");
    playBtnLoading->setVisible(false);

    // takes u to congreg lol
    auto playBtn = Button::createWithNode(
        ButtonSprite::create(
            "Play!",
            cw::font::big,
            themes::getButtonSquareSprite(theme)
        ),
        [this, playBtnLoading](Button* sender) {
            sender->setVisible(false);
            playBtnLoading->setVisible(true);

            if (auto pl = PlayLayer::get()) {
                if (pl->m_level->m_levelID == HORRIBLE_JUMPSCARES_CONGREG) return removeFromParent();

                log::info("Switching from ad to Congregation jumpscare");
                jumpscares::switchLevel(HORRIBLE_JUMPSCARES_CONGREG, false);
            } else {
                log::error("Player not in a level");
            };
        }
    );
    playBtn->setID("play-btn");
    playBtn->setPosition({ m_mainLayer->getScaledContentWidth() / 2.0f, 2.5f });

    playBtnLoading->setPosition(playBtn->getPosition());

    m_mainLayer->addChild(playBtn, 3);
    m_mainLayer->addChild(playBtnLoading, 2);

    cw::sfx::play(sfx::file::pop);

    return true;
}

RandomAd* RandomAd::create() {
    auto ret = new RandomAd();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    };

    delete ret;
    return nullptr;
}