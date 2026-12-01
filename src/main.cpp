#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// The player's icon/vehicle sprites live under PlayerObject::m_mainLayer. The game itself uses
// that layer's scale to flip the icon (negative Y = upside-down gravity, negative X = facing left
// in platformer). So we must never overwrite its scale with a plain number: we remember the value
// the game last set (the "base", sign included) and apply  base * our multiplier  on top of it.
//
// The `requires` check keeps the mod compiling (as a harmless no-op) if a future bindings
// version renames the member.
template <class P>
static CCNode* visualRoot(P* player) {
    if constexpr (requires { player->m_mainLayer; }) {
        return player->m_mainLayer;
    } else {
        return nullptr;
    }
}

struct ScaleState {
    float baseX = 1.f, baseY = 1.f; // what the game wants (incl. flips)
    float appX = 1.f, appY = 1.f;   // what we last applied
};

template <class P>
static void applyIconScale(P* player, ScaleState& st, float mx, float my) {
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

    // If the current scale isn't what we set last frame, the game changed it (flip, respawn...).
    float curX = root->getScaleX();
    float curY = root->getScaleY();
    if (curX != st.appX) st.baseX = curX;
    if (curY != st.appY) st.baseY = curY;

    st.appX = st.baseX * mx;
    st.appY = st.baseY * my;
    root->setScaleX(st.appX);
    root->setScaleY(st.appY);
}

class $modify(CISPlayLayer, PlayLayer) {
    struct Fields {
        bool wasApplied = false;
        ScaleState p1;
        ScaleState p2;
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

        applyIconScale(m_player1, m_fields->p1, sx, sy);
        applyIconScale(m_player2, m_fields->p2, sx, sy);
        m_fields->wasApplied = enabled;
    }
};
