#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include "AIEngine.h"
#include "AIUI.h"

using namespace geode::prelude;

// ──────────────────────────────────────────────
//  Global AI engine instance
// ──────────────────────────────────────────────
static AIEngine g_ai;

// ──────────────────────────────────────────────
//  PlayLayer hook
// ──────────────────────────────────────────────
class $modify(ProAILayer, PlayLayer) {
    // Per-instance UI node handle
    struct Fields {
        AIUI*   hud         = nullptr;
        bool    objectsReady = false;
    };

    // Called once objects are fully loaded
    // This is safe — GD calls this after all objects exist.
    bool init(GJGameLevel* level, bool p1, bool p2) {
        if (!PlayLayer::init(level, p1, p2)) return false;
        m_fields->objectsReady = false;

        // Create HUD overlay
        auto* hud = AIUI::create();
        if (hud) {
            hud->setPosition({4.f, CCDirector::get()->getWinSize().height - 88.f});
            hud->setZOrder(100);
            this->addChild(hud);
            m_fields->hud = hud;
        }

        return true;
    }

    // postUpdate: physics is settled, safe to act
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        // Guard: wait until objects exist before AI reads them
        if (!m_fields->objectsReady) {
            if (m_objects && m_objects->count() > 0) {
                m_fields->objectsReady = true;
                g_ai.onLevelReady(this);
            }
            return;
        }

        g_ai.tick(this, dt);

        // Update HUD every tick (cheap string ops)
        if (m_fields->hud) {
            m_fields->hud->updateStats(
                g_ai.getAttemptCount(),
                g_ai.getDeathCount(),
                g_ai.getPercent(),
                g_ai.isEnabled()
            );
        }
    }

    // resetLevel: clear AI state so stale data doesn't persist
    void resetLevel() {
        PlayLayer::resetLevel();
        g_ai.reset();
        m_fields->objectsReady = false;
        // Re-arm: objects reload after resetLevel completes next frame
    }

    // onQuit: safe destructor — free all AI buffers
    void onQuit() {
        g_ai.reset();
        g_ai.setEnabled(false);
        m_fields->hud = nullptr;  // autorelease handles CCNode
        PlayLayer::onQuit();
    }
};

// ──────────────────────────────────────────────
//  Keyboard shortcut: F1 toggles AI on/off
// ──────────────────────────────────────────────
class $modify(ProAIKeys, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat) {
        if (down && !repeat && key == enumKeyCodes::KEY_F1) {
            bool next = !g_ai.isEnabled();
            g_ai.setEnabled(next);
            Notification::create(
                next ? "ProAI Enabled" : "ProAI Disabled",
                NotificationIcon::Info
            )->show();
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat);
    }
};

// ──────────────────────────────────────────────
//  Mod entry point
// ──────────────────────────────────────────────
$on_mod(Loaded) {
    log::info("ProAI v1.0.0 loaded — press F1 in-game to toggle.");
}
