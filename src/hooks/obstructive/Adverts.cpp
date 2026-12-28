#include <hm.h>

#include <Util.h>

#include <horrible/API.h>

#include <util/Macros.h>
#include <util/Options.hpp>

#include <util/ui/RandomAd.hpp>

#include <rhatt/util/rng.hpp>
#include <rhatt/util/cursor.hpp>

#include <cue/Util.hpp>

#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace hm::prelude;

#define THIS_ID "ads"

static auto const o = Option::create(THIS_ID)
                          ->setName("Level Ads")
                          ->setDescription("While playing a level in normal mode, an ad for a random level will pop up on your screen from time to time.\n<cl>suggested by staticGD</c>")
                          ->setCategory(category::obstructive)
                          ->setSillyTier(SillyTier::Medium)
                          ->setOnline(true)
                          ->autoRegister();

class $modify(AdvertsPlayLayer, PlayLayer) {
    HORRIBLE_DELEGATE_HOOKS(THIS_ID);

    struct Fields final {
        Ref<RandomAd> ad = nullptr;
    };

    HORRIBLE_SETUP_INTERFACE_FUNC(on) {
        if (!on) {
            unschedule(schedule_selector(AdvertsPlayLayer::showAd));

            return;
        };

        cw::cursor::show();
        nextAd();
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        HORRIBLE_SETUP_INTERFACE_FUNC_NAME();
    }

    void nextAd() {
        auto delay = cw::rng::get(15.0f, 5.0f);
        log::trace("scheduling ad in {}s", delay);

        unschedule(schedule_selector(AdvertsPlayLayer::showAd));
        scheduleOnce(schedule_selector(AdvertsPlayLayer::showAd), delay);
    }

    void showAd(float) {
        auto f = m_fields.self();

        cue::resetNode(f->ad);

        if (auto popup = RandomAd::create()) {
            popup->show();
            f->ad = popup;
        };

        queueInMainThread([self = WeakRef(this)]() {
            if (auto s = self.lock()) s->nextAd();
        });
    }
};

HORRIBLE_TOGGLE_MODIFY(PlayLayer, AdvertsPlayLayer);