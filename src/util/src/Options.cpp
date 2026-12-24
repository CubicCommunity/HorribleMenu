#include "../Options.hpp"

#include <ranges>

#include <hm.h>

#include <horrible/API.h>

#include <rhatt/util/strings.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

std::vector<SharedOption> options::getAll() {
    auto opts = OptionManager::get()->getAllOptions();

    std::vector<SharedOption> out;
    out.reserve(opts.size());

    for (auto const& [id, opt] : opts) out.push_back(opt);

    return out;
}

bool options::isEnabled(ZStringView id) {
    return OptionManager::get()->isEnabled(id);
}

bool options::isPinned(ZStringView id) {
    return OptionManager::get()->isPinned(id);
}

bool options::isViewed(ZStringView id) {
    return OptionManager::get()->isViewed(id);
}

uint8_t options::getChance(std::string_view id) {
    return Mod::get()->getSettingValue<uint8_t>(fmt::format("{}-chance", id));
}

OptionSave options::get(ZStringView id) {
    return OptionManager::get()->getOption(id);
}

void options::set(ZStringView id, bool enable, bool pin, bool viewed) {
    OptionManager::get()->setOption(id, enable, pin, viewed);
}

size_t options::getDelegates(std::string_view id) noexcept {
    return OptionManager::get()->getDelegateCount(id);
}

std::vector<std::string> options::getAllCategories() {
    auto opts = OptionManager::get()->getAllCategories();

    std::vector<std::string> out;
    out.reserve(opts.size());

    for (auto const& id : opts | std::views::keys) out.push_back(id);

    return out;
}

bool options::doesCategoryExist(ZStringView category) {
    return cw::str::containsAny(category, getAllCategories());
}