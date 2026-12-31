#include "../extensions.hpp"

#include "../eclipse.hpp"
#include "../qolmod.hpp"

#include <hm.h>

#include <horrible/API.h>

#include <util/Options.hpp>

#include <ext/qolmod/CategoryExt.hpp>
#include <eclipse.eclipse-menu/eclipse.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define ECLIPSE_ID "eclipse.eclipse-menu"
#define QOLMOD_ID "thesillydoggo.qolmod"

namespace hm::ext {
    static constexpr auto ECLIPSE = ECLIPSE_ID;
    static constexpr auto QOLMOD = QOLMOD_ID;
};

void ext::registerOpt(SharedOption option) {
    if (option->getIntegration()->getID() != Mod::get()->getID()) return;

    static auto const ecl = Loader::get()->isModLoaded(hm::ext::ECLIPSE);
    static auto const qol = Loader::get()->isModLoaded(hm::ext::QOLMOD);

    if (ecl) eclipsemenu::registerOpt(option);
    if (qol) qolmodmenu::registerOpt(option);
}

void ext::setupInterface() {
    static auto const qol = Loader::get()->isModLoaded(hm::ext::QOLMOD);
    if (qol) qolmodmenu::setupInterface();
}

void ext::toggleOpt(std::string_view id, bool enable) {
    auto const i = Mod::get()->expandSpriteName(id);
    eclipsemenu::toggleOpt(i, enable);
}

namespace hm::ext::ecl {
    static eclipse::MenuTab& getMenuTab() {
        static auto inst = eclipse::MenuTab::find(Mod::get()->getName());
        return inst;
    }
};

void ext::eclipsemenu::registerOpt(SharedOption option) {
    hm::ext::ecl::getMenuTab()
        .addToggle(
            Mod::get()->expandSpriteName(option->getID()),
            option->getName(),
            [option](bool toggle) {
                OptionManager::get()->toggleOption(option->getID(), toggle);
                ext::toggleOpt(option->getID(), toggle);
            }
        )
        .setDescription(option->getDescription());
}

void ext::eclipsemenu::toggleOpt(std::string_view id, bool enable) {
    eclipse::config::set(id, enable);
}

void ext::qolmodmenu::registerOpt(SharedOption option) {}

void ext::qolmodmenu::setupInterface() {
    // qolmod::ext::addCustomCategory({
    //     .displayName = "Horrible Menu",
    //     .iconSpr = "icon.png"_spr,
    //     .categoryID = "main"_spr,
    //     .customFunc = [](CCMenu* self) {},
    // });
}