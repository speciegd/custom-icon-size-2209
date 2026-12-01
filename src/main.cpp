#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// The player's icon/vehicle sprites live under PlayerObject::m_mainLayer. Scaling that layer
// changes only how the icon looks: flipping/mini-scale (done on the PlayerObject itself) and the
// hitbox are left alone. The `requires` check keeps the mod compiling (as a harmless no-op) if a
// future bindings version renames the member.
template <class P>
static CCNode* visualRoot(P* player) {
    if constexpr (requires { player->m_mainLayer; }) {
        return player->m_mainLayer;
    } else {
        return nullptr;
    }
}

template <class P>
static void applyIconScale(P* player, float sx, float sy) {
    if (!player) return;
    auto root = visualRoot(player);
    if (!root) {
        static bool warned = false;
        if (!warned) {
            warned = true;
            log::warn("PlayerObject::m_mainLayer not available; icon size will not change");
        }
        return;
    }
    root->setScaleX(sx);
    root->setScaleY(sy);
}

class $modify(CISPlayLayer, PlayLayer) {
    struct Fields {
        bool wasApplied = false;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto mod = Mod::get();
        bool enabled = mod->getSettingValue<bool>("mod-enabled");

        float sx = 1.f;
        float sy = 1.f;
        if (enabled) {
            if (mod->getSettingValue<bool>("icon-size-extra-enabled")) {
                sx = static_cast<float>(mod->getSettingValue<double>("icon-size-x"));
                sy = static_cast<float>(mod->getSettingValue<double>("icon-size-y"));
            } else {
                sx = sy = static_cast<float>(mod->getSettingValue<double>("icon-size-overall"));
            }
        } else if (!m_fields->wasApplied) {
            return; // nothing to undo
        }

        applyIconScale(m_player1, sx, sy);
        applyIconScale(m_player2, sx, sy);
        m_fields->wasApplied = enabled;
    }
};
