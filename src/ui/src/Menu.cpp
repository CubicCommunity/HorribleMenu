#include "../Menu.h"

#include "../MenuOptionCell.hpp"
#include "../MenuCredits.hpp"
#include "../MenuFilterCells.hpp"
#include "../MenuSafeModePopup.hpp"

#include <hm.h>

#include <Util.h>

#include <util/Options.hpp>
#include <util/Themes.hpp>

#include <asp/iter.hpp>

#include <rhatt/ui/utils.hpp>

#include <rhatt/util/colors.hpp>
#include <rhatt/util/strings.hpp>

#include <cue/DropdownNode.hpp>

#include <Geode/ui/Scrollbar.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/LazySprite.hpp>
#include <Geode/ui/GeodeUI.hpp>

#include <Geode/utils/terminate.hpp>

#include <Geode/binding/GameToolbox.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

Menu* Menu::s_inst = nullptr;

struct Menu::Impl final {
    bool devMode = Mod::get()->getSettingValue<bool>("dev-mode");

    SillyTier selectedTier = SillyTier::None;
    std::string selectedCategory;

    std::string searchText;

    bool showIncompatible = Mod::get()->getSettingValue<bool>("show-incompatible");

    ScrollLayer* optionList = nullptr;
    ScrollLayer* categoryList = nullptr;
    TextInput* searchInput = nullptr;

    bool hasInternet = GameToolbox::doWeHaveInternet();
    bool hideIfOffline = Mod::get()->getSettingValue<bool>("hide-if-offline");

    MenuNothingNode* nothingLabel = nullptr;

    bool safeMode = OptionManager::get()->shouldBeSafeMode();
    std::string theme;

    GLubyte bdOpacity = Mod::get()->getSettingValue<GLubyte>("menu-backdrop-opacity");

    bool forceAnim = Mod::get()->getSettingValue<bool>("menu-force-animation");
    bool useLegacy = Mod::get()->getSettingValue<bool>("menu-legacy-ui");

    CCNodeRGBA* extraMenu = nullptr;
    Label* debLabel = nullptr;

    CCNode* safeModeContainer = nullptr;

    LazySprite* themeBackground = nullptr;
    CCClippingNode* themeBgContainer = nullptr;

    cue::DropdownNode* sillyFilterDropdown = nullptr;

    std::vector<Ref<MenuCategoryFilterCell>> categoryItems;

    void filterOptions(std::vector<SharedOption>&& optList, SillyTier tier = SillyTier::None, ZStringView category = "") {
        optionList->m_contentLayer->removeAllChildren();

        auto useCategory = !category.empty() && options::doesCategoryExist(category);
        auto searchLower = cw::str::toLower(searchText);

        auto list = asp::iter::consume(optList)
                        .filter([this, tier, category, useCategory, search = std::move(searchLower)](SharedOption const& o) {
                            auto tierMatches = tier == SillyTier::None || tier == o->getSillyTier();
                            auto categoryMatches = !useCategory || (o->getCategory() == category);

                            auto searchMatches = true;
                            if (!search.empty()) searchMatches = cw::str::contains(cw::str::toLower(o->getName()), search) || cw::str::contains(cw::str::toLower(o->getID()), search) || cw::str::contains(cw::str::toLower(o->getCategory()), search);

                            auto onlineCompat = o->isOnline() ? hasInternet || !hideIfOffline : true;

                            return tierMatches && categoryMatches && searchMatches && onlineCompat;
                        })
                        .collect();

        std::sort(list.begin(), list.end(), [](auto const& a, auto const& b) -> bool {
            return options::isPinned(a->getID()) > options::isPinned(b->getID());
            return false;
        });

        auto empty = list.empty();

        nothingLabel->setVisible(empty);
        optionList->setVisible(!empty);

        if (!empty) {
            for (auto& o : list) {
                if (auto modOption = MenuOptionCell::create(
                        { optionList->m_contentLayer->getScaledContentWidth(), 32.5f },
                        o,
                        theme,
                        devMode,
                        hasInternet
                    )) {
                    if (modOption->isCompatible() || showIncompatible) {
                        modOption->setPinCallback([this]() {
                            filterOptions(options::getAll(), selectedTier, selectedCategory);  // re-filter to update sorting
                        });

                        optionList->m_contentLayer->addChild(modOption);
                    } else {
                        log::error("{} is incompatible with the current platform", o->getID());
                        cue::resetNode(modOption);
                    };
                };
            };
        };

        log::trace("Finished sorting {} options", list.size());

        optionList->m_contentLayer->updateLayout();
        optionList->scrollToTop();
    }

    Label* createFilterLabel(std::string text, std::string id, CCPoint const& pos) {
        auto label = Label::create(std::move(text), cw::font::big);
        label->setID(std::move(id));
        label->setScale(0.375f);
        label->setAnchorPoint(cw::anchor::center);
        label->setPosition(pos);

        return label;
    }
};

Menu::Menu() : m_impl(std::make_unique<Impl>()) {}
Menu::~Menu() = default;

void Menu::setupSafeModeNode(bool safeMode) {
    if (m_impl->safeModeContainer) {
        m_impl->safeModeContainer->removeAllChildren();

        auto icon = CCSprite::createWithSpriteFrameName(safeMode ? "GJ_completesIcon_001.png" : "GJ_deleteIcon_001.png");
        icon->setScale(0.425f);

        m_impl->safeModeContainer->addChild(icon);

        auto label = Label::create(safeMode ? "Safe Mode ON" : "Safe Mode OFF", cw::font::big);
        label->setScale(0.325f);
        label->setColor(safeMode ? cw::colors::green : cw::colors::red);

        m_impl->safeModeContainer->addChild(label);

        auto infoBtn = Button::createWithSpriteFrameName(
            cw::sprites::info,
            [safeMode](auto) {
                cw::showAlert(
                    "Safe Mode",
                    fmt::format("{}\n\nUsing this mod's features in gameplay <cr>can count as cheating</c>, be sure to <cl>keep Safe Mode enabled while using options in gameplay</c>.\n\n<cy>You can toggle Safe Mode in settings.</c>", safeMode ? "Currently <cc>enabled</c>, meaning <co>progress on levels WILL NOT save</c>!" : "Currently <cy>disabled</c>, meaning <cf>progress on levels WILL save</c>!"),
                    "OK",
                    safeMode ? "Manage" : nullptr,
                    [](auto, bool ok) {
                        if (ok) MenuSafeModePopup::create()->show();
                    }
                );
            }
        );
        infoBtn->setID("info-btn");
        infoBtn->setScale(0.375f);

        m_impl->safeModeContainer->addChild(infoBtn);

        m_impl->safeModeContainer->updateLayout();
    };

    if (m_impl->safeMode != safeMode) m_impl->safeMode = safeMode;
}

void Menu::setupImageBackground(asp::fs::PathView path) {
    cue::resetNode(m_impl->themeBackground);

    if (asp::fs::exists(path)) {
        if (m_impl->themeBgContainer) {
            m_impl->themeBackground = LazySprite::create(m_bgSprite->getScaledContentSize(), false);
            m_impl->themeBackground->setID("theme-bg");
            m_impl->themeBackground->setPosition(m_bgSprite->getScaledContentSize() / 2.0f);

            m_impl->themeBackground->setLoadCallback([this, bg = m_impl->themeBackground](Result<> res) {
                if (res.isOk()) {
                    cue::rescaleToMatch(bg, m_bgSprite, true);
                    bg->setOpacity(100);

                    log::debug("Successfully loaded theme background");
                } else if (res.isErr()) {
                    log::error("Failed to load theme background: {}", res.unwrapErr());
                } else {
                    log::error("Failed to load theme background for an unknown reason");
                };
            });

            m_impl->themeBgContainer->addChild(m_impl->themeBackground);
            m_impl->themeBackground->loadFromFile(path);
        };
    };
}

void Menu::setupSillyFilterDropdown(CCPoint const& pos) {
    cue::resetNode(m_impl->sillyFilterDropdown);

    m_impl->sillyFilterDropdown = cue::DropdownNode::create(
        to4B(cw::colors::black, 0),
        m_impl->categoryList->getScaledContentWidth(),
        17.5f,
        43.75f
    );
    m_impl->sillyFilterDropdown->setID("silly-filter-dropdown");
    m_impl->sillyFilterDropdown->setAnchorPoint({ 0.5, 1 });
    m_impl->sillyFilterDropdown->setPosition(pos);

    m_impl->sillyFilterDropdown->setCallback([this](auto, CCNode* node) {
        if (auto cell = typeinfo_cast<MenuSillyFilterCell*>(node)) {
            if (m_impl->selectedTier != cell->getSillyTier()) m_impl->filterOptions(options::getAll(), cell->getSillyTier(), m_impl->selectedCategory);
            m_impl->selectedTier = cell->getSillyTier();
        };
    });

    constexpr TierFilterBtnData filterBtns[] = {
        { SillyTier::None, "Any", "filter-none-btn", cw::colors::white },
        { SillyTier::Low, "Low", "filter-low-btn", cw::colors::green },
        { SillyTier::Medium, "Medium", "filter-medium-btn", cw::colors::yellow },
        { SillyTier::High, "High", "filter-high-btn", cw::colors::red },
    };

    for (auto const& fBtn : filterBtns) {
        if (auto cell = MenuSillyFilterCell::create(
                { m_impl->sillyFilterDropdown->getScaledContentWidth(), 16.5f },
                fBtn.tier,
                fBtn.id,
                fBtn.label,
                fBtn.color
            )) {
            m_impl->sillyFilterDropdown->addCell(cell);
        } else {
            log::error("Failed to create filter button");
        };
    };

    m_mainLayer->addChild(m_impl->sillyFilterDropdown, 9);
}

void Menu::showAnimation() {
    if (m_impl->forceAnim || !m_noElasticity) {
        stopAllActions();
        m_mainLayer->stopAllActions();

        setOpacity(0);
        m_mainLayer->setScale(0.0f);

        m_closeBtn->setOpacity(0);
        m_impl->extraMenu->setOpacity(0);
        m_impl->debLabel->setOpacity(0);

        static constexpr auto dur = 0.25f;
#define HORRIBLE_FADEIN_ACTION CCEaseExponentialInOut::create(CCFadeTo::create(dur, 255))

        m_closeBtn->runAction(HORRIBLE_FADEIN_ACTION);
        m_impl->extraMenu->runAction(HORRIBLE_FADEIN_ACTION);
        m_impl->debLabel->runAction(CCEaseExponentialInOut::create(CCFadeTo::create(dur, m_impl->devMode ? 200 : 100)));

        runAction(CCEaseExponentialInOut::create(CCFadeTo::create(dur, m_impl->bdOpacity)));
        m_mainLayer->runAction(CCEaseExponentialInOut::create(CCScaleTo::create(dur, 1.0f)));
    } else {
        setOpacity(m_impl->bdOpacity);
    };
}

bool Menu::init(std::optional<std::string> theme) {
    m_impl->theme = theme.has_value() ? std::move(*theme) : Mod::get()->getSettingValue<std::string>("theme");

    if (!Popup::init(450.0f, 280.0f, themes::getBackgroundSprite(m_impl->theme))) return false;

    auto btns = themes::getCircleBaseColor(m_impl->theme);

    if (m_impl->useLegacy) {
        setOpacity(m_impl->bdOpacity);
        setCloseButtonSpr(themes::createThemeCircleSprite(btns));
    } else {
        cue::resetNode(m_closeBtn);

        m_closeBtn = Button::createWithNode(
            themes::createThemeCircleSprite(btns),
            [this](Button* sender) {
                this->onClose(sender);
            }
        );
        m_closeBtn->setID("close-btn");
        m_closeBtn->setScaleMultiplier(1.25f);

        addChildAtPosition(m_closeBtn, Anchor::TopLeft, { m_closeBtn->getScaledContentWidth() * 0.625f, -(m_closeBtn->getScaledContentHeight() * 0.625f) }, false);
    };

    setID("options"_spr);
    setTitle("Horrible Options");

    m_bgSprite->setZOrder(-9);

    auto const mainLayerSize = m_mainLayer->getScaledContentSize();

    m_impl->themeBgContainer = CCClippingNode::create(m_bgSprite);
    m_impl->themeBgContainer->setAnchorPoint(m_bgSprite->getAnchorPoint());
    m_impl->themeBgContainer->setContentSize(m_bgSprite->getScaledContentSize());
    m_impl->themeBgContainer->setPosition(m_bgSprite->getPosition());
    m_impl->themeBgContainer->setAlphaThreshold(0.0f);

    m_mainLayer->addChild(m_impl->themeBgContainer, -8);

    auto border = cue::createBackground(
        m_bgSprite->getScaledContentSize(),
        {
            .opacity = 255,
            .texture = "GJ_square07.png",
            .id = "",
        }
    );
    border->setPosition(m_bgSprite->getScaledContentSize() / 2.0f);

    m_mainLayer->addChild(border, -1);

    // scroll layer
    m_impl->categoryList = ScrollLayer::create({ (mainLayerSize.width / 3.0f) - 20.0f, 100.0f });
    m_impl->categoryList->setID("category-list");
    m_impl->categoryList->setAnchorPoint(cw::anchor::center);
    m_impl->categoryList->ignoreAnchorPointForPosition(false);
    m_impl->categoryList->setPosition({ mainLayerSize.width - 82.5f, (mainLayerSize.height - 70.0f) - (m_impl->categoryList->getScaledContentHeight() / 2.0f) });

    m_impl->categoryList->m_contentLayer->setLayout(ScrollLayer::createDefaultListLayout());

    auto cats = options::getAllCategories();  // mrrp meow
    std::vector<std::string> sortedCats(cats.begin(), cats.end());

    std::sort(sortedCats.begin(), sortedCats.end(), [](auto const& a, auto const& b) {
        return cw::str::toLower(a) < cw::str::toLower(b);
    });

    auto misc = std::find_if(sortedCats.begin(), sortedCats.end(), [](auto const& s) {
        return s == category::misc;
    });

    if (misc != sortedCats.end()) {
        auto miscCat = *misc;

        sortedCats.erase(misc);
        sortedCats.push_back(std::move(miscCat));
    };

    for (auto const& category : sortedCats) {
        if (auto categoryItem = MenuCategoryFilterCell::create({ m_impl->categoryList->getScaledContentWidth(), 20.0f }, category)) {
            categoryItem->setToggleCallback([this](std::string_view category, bool enabled) {
                if (enabled) {
                    m_impl->selectedCategory = category;

                    for (auto const& cat : m_impl->categoryItems) {
                        if (cat->getCategory() != category) cat->setToggled(false);
                    };
                } else if (m_impl->selectedCategory == category) {
                    m_impl->selectedCategory.clear();
                };

                m_impl->filterOptions(options::getAll(), m_impl->selectedTier, m_impl->selectedCategory);
            });

            m_impl->categoryList->m_contentLayer->addChild(categoryItem);
            m_impl->categoryItems.push_back(categoryItem);
        };
    };

    m_impl->categoryList->m_contentLayer->updateLayout();
    m_impl->categoryList->scrollToTop();

    auto categoryListBg = cue::createBackground(
        { m_impl->categoryList->getScaledContentWidth() + 7.5f, m_impl->categoryList->getScaledContentHeight() + 7.5f },
        {
            .cornerRoundness = -0.875f,
            .zOrder = 1,
            .id = "",
        }
    );
    categoryListBg->setPosition(m_impl->categoryList->getPosition());

    m_mainLayer->addChild(categoryListBg);

    m_mainLayer->addChild(m_impl->createFilterLabel("Categories", "category-list-label", { m_impl->categoryList->getPositionX(), mainLayerSize.height - 57.5f }), 1);

    m_impl->optionList = ScrollLayer::create({ (mainLayerSize.width / 1.5f) - 43.75f, mainLayerSize.height - 93.25f });
    m_impl->optionList->setID("options-list");
    m_impl->optionList->setAnchorPoint(cw::anchor::center);
    m_impl->optionList->ignoreAnchorPointForPosition(false);
    m_impl->optionList->setPosition({ (mainLayerSize.width / 2.0f) - 82.5f, (mainLayerSize.height / 2.0f) - 31.25f });

    m_impl->optionList->m_contentLayer->setLayout(ScrollLayer::createDefaultListLayout(3.75f));

    auto optionListScroll = Scrollbar::create(m_impl->optionList);
    optionListScroll->setID("option-list-scrollbar");
    optionListScroll->setPosition({ m_impl->optionList->getPositionX() + (m_impl->optionList->getScaledContentWidth() / 1.825f), m_impl->optionList->getPositionY() });

    auto optionListBg = cue::createBackground(
        { m_impl->optionList->getScaledContentWidth() + 8.75f, m_impl->optionList->getScaledContentHeight() + 10.0f },
        {
            .cornerRoundness = -0.75f,
            .id = "",
        }
    );
    optionListBg->setPosition(m_impl->optionList->getPosition());

    m_mainLayer->addChild(optionListBg);

    m_impl->nothingLabel = MenuNothingNode::create(m_impl->optionList->getScaledContentSize(), m_impl->optionList->getPosition());
    m_mainLayer->addChild(m_impl->nothingLabel, 9);

    // add search bar
    m_impl->searchInput = TextInput::create(m_impl->optionList->getScaledContentWidth() + 11.25f, "Search...", cw::font::big);
    m_impl->searchInput->setID("search-input");
    m_impl->searchInput->setAnchorPoint({ 0, 0.5 });
    m_impl->searchInput->setPosition({ 10.0f, mainLayerSize.height - 51.25f });

    m_impl->searchInput->setCallback([this](std::string str) {
        m_impl->searchText = std::move(str);
        m_impl->filterOptions(
            options::getAll(),
            m_impl->selectedTier,
            m_impl->selectedCategory
        );  // lets search this crap
    });

    m_mainLayer->addChild(m_impl->searchInput);

    // add a list button background
    auto filterContainerBg = cue::createBackground(
        { (mainLayerSize.width / 3.0f), mainLayerSize.height - 45.0f },
        {
            .id = "",
        }
    );
    filterContainerBg->setPosition({ mainLayerSize.width - 82.5f, (mainLayerSize.height / 2.0f) - 12.5f });

    m_mainLayer->addChild(filterContainerBg);

    auto filterContainerLabel = Label::create("Filters", cw::font::gold);
    filterContainerLabel->setID("filter-container-label");
    filterContainerLabel->setScale(0.375f);
    filterContainerLabel->setAnchorPoint({ 0.5, 0 });
    filterContainerLabel->setAlignment(Label::Alignment::Center);
    filterContainerLabel->setPosition({ filterContainerBg->getPositionX(), mainLayerSize.height - 50.0f });

    m_mainLayer->addChild(filterContainerLabel);

    CCPoint const dropdownPos = { filterContainerLabel->getPositionX(), 88.75f };
    setupSillyFilterDropdown(dropdownPos);

    // adding now to fix touch issue with cue dropdown
    m_mainLayer->addChild(m_impl->categoryList, 9);

    // same here lol
    m_mainLayer->addChild(m_impl->optionList, 9);
    m_mainLayer->addChild(optionListScroll);

    m_mainLayer->addChild(m_impl->createFilterLabel("Silliness", "silly-filter-label", { m_impl->categoryList->getPositionX(), m_impl->sillyFilterDropdown->getPositionY() + 8.75f }), 1);

    auto filterHint = Label::create(
        "Use different filters to search for certain options faster. Press the pin icon on an option cell to pin it to the top of the list.",
        cw::font::chat
    );
    filterHint->setID("filter-hint");
    filterHint->setScale(0.5f);
    filterHint->setAlignment(Label::Alignment::Center);
    filterHint->setPosition({ filterContainerBg->getPositionX(), 47.5f });
    filterHint->setMaxWidth(categoryListBg->getScaledContentWidth() * 2.0f);  // ????? label what r u doing

    m_mainLayer->addChild(filterHint, 1);

    // get all the options data
    m_impl->filterOptions(options::getAll());
    log::debug("Processed {} options", options::getAll().size());

    auto socialContainerLayout = RowLayout::create()
                                     ->setGap(1.25f)
                                     ->setAutoScale(false)
                                     ->setAxisReverse(true)
                                     ->setAxisAlignment(AxisAlignment::End)
                                     ->setAutoGrowAxis(0.0f);

    auto socialContainer = CCNode::create();
    socialContainer->setID("social-container");
    socialContainer->setAnchorPoint({ 1, 0.5 });
    socialContainer->setPosition({ mainLayerSize.width - 8.75f, mainLayerSize.height - 20.0f });
    socialContainer->setLayout(socialContainerLayout);

#define NOTIFY_INTERNET_IF_OFFLINE \
    if (!m_impl->hasInternet) return Notification::create("An internet connection is required.", NotificationIcon::Error)->show()

    // #define NOTIFY_IF_LOGGED_OUT \
//     if (!argon::signedIn()) return Notification::create("You must be logged in!", NotificationIcon::Warning)->show()

    auto socialBtns = std::to_array<SocialBtnData>(
        {
            {
                "btn_credits.png"_spr,
                "credits-btn",
                [this](auto) {
                    if (auto popup = MenuCredits::create(m_impl->theme)) popup->show();
                },
            },
            // {
            //     "btn_ideas.png"_spr,
            //     "suggestions-btn",
            //     [this](auto) {
            //         NOTIFY_INTERNET_IF_OFFLINE;
            //         NOTIFY_IF_LOGGED_OUT;
            //         if (auto popup = MenuSuggest::create(m_impl->theme)) popup->show();
            //     },
            // },
            {
                "gj_discordIcon_001.png",
                "discord-btn",
                [this](auto) {
                    NOTIFY_INTERNET_IF_OFFLINE;

                    // if (!argon::signedIn()) {
                    cw::showAlert(
                        "Discord",
                        "Join the <cf>Cubic Studios</c> <cj>official community Discord server</c>?",
                        "Cancel",
                        "OK",
                        [](auto, bool ok) {
                            if (ok) web::openLinkInBrowser("https://www.dsc.gg/cubic");
                        }
                    );

                    return;
                    // };

                    // if (auto popup = MenuDiscord::create(m_impl->theme)) popup->show();
                },
            },
            {
                "btn_kofi.png"_spr,
                "support-us-btn",
                [this](auto) {
                    openSupportPopup(Mod::get());
                },
            },
        }
    );

    for (auto& socialBtn : socialBtns) {
        if (auto btn = Button::createWithSpriteFrameName(
                socialBtn.sprite,
                std::move(socialBtn.callback)
            )) {
            btn->setID(std::move(socialBtn.id));

            cue::rescaleToMatch(btn, 23.75f);

            socialContainer->addChild(btn);
        } else {
            log::error("Failed to create social button");
        };
    };

    m_mainLayer->addChild(socialContainer);
    socialContainer->updateLayout();

    auto safeModeContainerLayout = RowLayout::create()
                                       ->setGap(2.5f)
                                       ->setAutoScale(false)
                                       ->setAutoGrowAxis(0.0f);

    m_impl->safeModeContainer = CCNode::create();
    m_impl->safeModeContainer->setID("safe-mode-container");
    m_impl->safeModeContainer->setAnchorPoint({ 0.5, 0 });
    m_impl->safeModeContainer->setPosition({ filterContainerBg->getPositionX(), 15.0f });
    m_impl->safeModeContainer->setLayout(safeModeContainerLayout);

    m_mainLayer->addChild(m_impl->safeModeContainer, 9);

    setupSafeModeNode(m_impl->safeMode);
    setupImageBackground(Mod::get()->getSettingValue<asp::fs::Path>("theme-background"));

    auto loader = Loader::get();

    m_impl->debLabel = Label::create(
        m_impl->devMode ? fmt::format("{} ({}) {} ({}, Geode {}, GD {})", Mod::get()->getName(), Mod::get()->getID(), Mod::get()->getVersion().toVString(), platform::getString(), loader->getVersion(), loader->getGameVersion()) : fmt::format("{} {} ", Mod::get()->getName(), Mod::get()->getVersion().toVString()),
        "chatFont.fnt"
    );
    m_impl->debLabel->setID("debug-label");
    m_impl->debLabel->setScale(m_impl->devMode ? 0.5f : 0.375f);
    m_impl->debLabel->setAlignment(Label::Alignment::Center);
    m_impl->debLabel->setOpacity(m_impl->devMode ? 200 : 100);
    m_impl->debLabel->setAnchorPoint({ 0.5, 0 });

    addChildAtPosition(m_impl->debLabel, Anchor::Bottom, { 0.0f, m_impl->devMode ? 4.25f : 7.5f }, false);

    auto extraMenuLayout = ColumnLayout::create()
                               ->setGap(3.75f)
                               ->setAutoScale(false)
                               ->setAxisAlignment(AxisAlignment::End)
                               ->setAutoGrowAxis(0.0f)
                               ->setGrowCrossAxis(true);

    if (!m_impl->useLegacy) {
        m_impl->extraMenu = CCNodeRGBA::create();
        m_impl->extraMenu->setID("extras-menu");
        m_impl->extraMenu->setAnchorPoint({ 1, 0 });
        m_impl->extraMenu->setCascadeOpacityEnabled(true);
        m_impl->extraMenu->setLayout(extraMenuLayout);

        addChildAtPosition(m_impl->extraMenu, Anchor::BottomRight, { -5.0f, 5.0f }, false);
    };

    auto settingsBtn = Button::createWithNode(
        CircleButtonSprite::createWithSpriteFrameName(
            "settings.png"_gode,
            1.0f,
            btns
        ),
        [](auto) {
            openSettingsPopup(Mod::get());
        }
    );
    settingsBtn->setID("settings-btn");
    settingsBtn->setScale(0.625f);

    auto resetFiltersBtnSpr = CircleButtonSprite::createWithSpriteFrameName(
        "reload.png"_gode,
        1.0f,
        btns,
        CircleBaseSize::Small
    );
    resetFiltersBtnSpr->setTopOffset({ 1.0f, -0.25f });

    auto resetFiltersBtn = Button::createWithNode(
        resetFiltersBtnSpr,
        [this, dropdownPos](auto) {
            cw::showAlert(
                "Reset Filters",
                "Would you like to <cr>reset all search filters</c>?\n<cy>This will not clear your pins.</c>",
                "Cancel",
                "OK",
                [this, &dropdownPos](auto, bool ok) {
                    if (ok) {
                        m_impl->selectedTier = SillyTier::None;
                        m_impl->selectedCategory.clear();

                        for (auto const& cat : m_impl->categoryItems) {
                            cat->setToggled(false);
                        };

                        m_impl->filterOptions(options::getAll(), m_impl->selectedTier, m_impl->selectedCategory);
                        setupSillyFilterDropdown(dropdownPos);
                    };
                }
            );
        }
    );
    resetFiltersBtn->setID("reset-filters-btn");
    resetFiltersBtn->setScale(0.75f);
    resetFiltersBtn->setPositionX(m_mainLayer->getScaledContentWidth());

    if (m_impl->useLegacy) {
        m_mainLayer->addChildAtPosition(settingsBtn, Anchor::BottomLeft, {}, false);
        m_mainLayer->addChildAtPosition(resetFiltersBtn, Anchor::BottomRight, {}, false);
    } else {
        m_impl->extraMenu->addChild(settingsBtn);
        m_impl->extraMenu->addChild(resetFiltersBtn);

        m_impl->extraMenu->updateLayout();
    };

    addEventListener(
        SettingChangedEvent(Mod::get(), setting::SafeMode),
        [this](std::shared_ptr<SettingV3> setting) {
            if (!Mod::get()->getSettingValue<bool>(setting::DynamicSafeMode)) {
                auto settingBool = std::static_pointer_cast<BoolSettingV3>(setting);
                setupSafeModeNode(settingBool->getValue());
            };
        }
    );

    addEventListener(
        SettingChangedEvent(Mod::get(), setting::DynamicSafeMode),
        [this](std::shared_ptr<SettingV3>) {
            setupSafeModeNode(OptionManager::get()->shouldBeSafeMode());
        }
    );

    addEventListener(
        SettingChangedEvent(Mod::get(), "theme-background"),
        [this](std::shared_ptr<SettingV3> setting) {
            auto settingPath = std::static_pointer_cast<FileSettingV3>(setting);
            setupImageBackground(settingPath->getValue());
        }
    );

    addEventListener(
        OptionCheatingEvent(),
        [this](bool cheating) {
            if (Mod::get()->getSettingValue<bool>(setting::DynamicSafeMode)) setupSafeModeNode(cheating);
        }
    );

    return true;
}

void Menu::onEnter() {
    Popup::onEnter();

    MenuEvent().send(this, true);
    s_inst = this;

    if (!m_impl->useLegacy) showAnimation();
}

void Menu::onExit() {
    auto scene = CCScene::get();

    if (auto credits = scene->getChildByType<MenuCredits>()) credits->removeFromParent();
    // if (auto suggest = scene->getChildByType<MenuSuggest>()) suggest->removeFromParent();
    // if (auto discord = scene->getChildByType<MenuDiscord>()) discord->removeFromParent();
    // if (auto kofi = scene->getChildByType<MenuKofi>()) kofi->removeFromParent();

    MenuEvent().send(nullptr, false);

    s_inst = nullptr;

    Popup::onExit();
}

Menu*& Menu::get() noexcept {
    return s_inst;
}

Menu* Menu::create(std::optional<std::string> theme) {
    auto ret = new Menu();
    if (ret->init(std::move(theme))) {
        ret->autorelease();
        return ret;
    };

    delete ret;
    return nullptr;
}