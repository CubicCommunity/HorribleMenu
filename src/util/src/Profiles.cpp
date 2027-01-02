#include "../Profiles.hpp"

#include <ranges>

#include <hm.h>

#include <horrible/API.h>

#include <rhatt/util/rng.hpp>

#include <asp/fs/fs.hpp>

#include <Geode/loader/Mod.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

Result<OptionProfile> matjson::Serialize<OptionProfile>::fromJson(Value const& value) {
    OptionProfile out;

    GEODE_UNWRAP_INTO(out.id, value["id"].asString());
    GEODE_UNWRAP_INTO(out.options, value["options"].as<ProfileOptionSet>());

    return Ok(std::move(out));
}

matjson::Value matjson::Serialize<OptionProfile>::toJson(OptionProfile const& value) {
    Value out;
    out["id"] = value.id;
    out["options"] = value.options;

    return out;
}

namespace hm::impl {
    static auto getProfileDir() {
        return Mod::get()->getSaveDir() / "profiles";
    }

    static auto getProfilePath(std::string_view name) {
        return getProfileDir() / fmt::format("{}.json", name);
    }
};

OptionProfile ProfileParser::newProfile() {
    ProfileOptionSet set;

    auto const& opts = OptionManager::get()->getAllOptions();
    set.reserve(opts.size());

    for (auto const& opt : opts | std::views::values) set.insert(opt->getIDHash());

    return {
        .id = cw::fmtNum(fnv1aHash(cw::rng::internal::generateUUID())),
        .options = std::move(set),
    };
}

Result<void, file::FileError> ProfileParser::saveProfile(OptionProfile const& profile) {
    return file::writeToJson(hm::impl::getProfilePath(profile.id), profile);
}

arc::Future<Result<OptionProfile>> ProfileParser::loadProfile(asp::fs::PathView path) {
    GEODE_CO_UNWRAP_INTO(auto json, file::readJson(path));
    GEODE_CO_UNWRAP_INTO(auto profile, json.as<OptionProfile>());

    m_profiles[profile.id] = profile;
    co_return Ok(std::move(profile));
}

arc::Future<std::reference_wrapper<StringMap<OptionProfile> const>> ProfileParser::loadAllProfiles() {
    if (auto iterRes = asp::fs::iterDir(hm::impl::getProfileDir()); iterRes.isOk()) {
        for (auto const& path : std::move(iterRes).unwrap()) {
            if (path.isErr()) continue;
            (void)co_await loadProfile(path.unwrap().path);
        };
    };

    co_return std::ref(m_profiles);
}