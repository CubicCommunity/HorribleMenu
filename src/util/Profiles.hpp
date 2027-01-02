#pragma once

#include <matjson.hpp>

#include <rhatt/base/Singleton.hpp>

#include <Geode/utils/file.hpp>
#include <Geode/utils/StringMap.hpp>

namespace cs::brkd::horrible {
    namespace util {
        using ProfileOptionSet = std::unordered_set<uint64_t>;

        struct OptionProfile final {
            std::string id;
            ProfileOptionSet options;
        };

        class ProfileParser final : public cw::base::Singleton<ProfileParser> {
            geode::utils::StringMap<OptionProfile> m_profiles;

        public:
            static OptionProfile newProfile();

            geode::Result<void, geode::utils::file::FileError> saveProfile(OptionProfile const&);
            std::optional<OptionProfile> getProfile(std::string_view id);

            arc::Future<geode::Result<OptionProfile>> loadProfile(asp::fs::PathView path);

            arc::Future<std::reference_wrapper<geode::utils::StringMap<OptionProfile> const>> loadAllProfiles();
        };
    };
};

template <>
struct matjson::Serialize<cs::brkd::horrible::util::OptionProfile> final {
    static geode::Result<cs::brkd::horrible::util::OptionProfile> fromJson(Value const& value);
    static Value toJson(cs::brkd::horrible::util::OptionProfile const& value);
};