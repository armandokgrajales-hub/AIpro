#pragma once
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <optional>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>
#include <random>
#include <functional>

using namespace geode::prelude;

// ──────────────────────────────────────────────
//  Constants
// ──────────────────────────────────────────────
static constexpr float SCAN_WINDOW_BEHIND  = 500.f;
static constexpr float SCAN_WINDOW_AHEAD   = 2000.f;
static constexpr float PORTAL_REACT_DELAY  = 0.02f;  // 20 ms human re-orient
static constexpr float SHIP_OSCILLATION    = 0.05f;  // Y micro-wobble
static constexpr float SWING_VEL_THRESHOLD = 5.f;    // avoid infinite flick
static constexpr float PID_KP              = 1.2f;
static constexpr float PID_KI              = 0.01f;
static constexpr float PID_KD              = 0.4f;
static constexpr int   PHYSICS_TPS         = 240;

// ──────────────────────────────────────────────
//  Object category helper
// ──────────────────────────────────────────────
enum class ObjCategory {
    Hazard,     // spikes, sawblades, etc.
    Orb,        // jump / dash orbs
    Portal,     // gravity, mirror, size, speed
    Platform,   // solid ground
    Trigger,    // cosmetic / non-physics
    Other
};

ObjCategory categorizeObject(GameObject* obj);
bool        isPhysicsRelevant(GameObject* obj);

// ──────────────────────────────────────────────
//  Pathfinder result
// ──────────────────────────────────────────────
struct PathResult {
    bool  shouldPress   = false;
    bool  shouldRelease = false;
    float holdDuration  = 0.f;   // seconds, 0 = tap
    int   jitterFrames  = 0;     // frames to wait before acting
};

// ──────────────────────────────────────────────
//  AIEngine
// ──────────────────────────────────────────────
class AIEngine {
public:
    AIEngine();
    ~AIEngine();

    // Called once objects are ready
    void onLevelReady(PlayLayer* pl);
    // Called every postUpdate tick
    void tick(PlayLayer* pl, float dt);
    // Clean up on level exit
    void reset();

    // Counters / stats
    int  getAttemptCount()  const { return m_attemptCount; }
    int  getDeathCount()    const { return m_deathCount; }
    float getPercent()      const { return m_currentPercent; }

    bool isEnabled()        const { return m_enabled; }
    void setEnabled(bool v)       { m_enabled = v; }

private:
    // ── State ──
    bool          m_enabled         = false;
    bool          m_levelReady      = false;
    bool          m_portalDelay     = false;
    float         m_portalTimer     = 0.f;
    float         m_currentPercent  = 0.f;
    int           m_attemptCount    = 0;
    int           m_deathCount      = 0;
    float         m_levelLength     = 0.f;

    // Learning curve: target fail percent per attempt (decreases)
    float         m_learningFailPct = 0.f;
    bool          m_isFirstRun      = true;

    // Physics accumulator for TPS lock
    float         m_physAccum       = 0.f;
    float         m_physStep        = 1.f / PHYSICS_TPS;

    // Dual mode: stagger offset (seconds)
    float         m_dualStagger     = 0.0f;

    // PID state (Ship/Swing)
    float         m_pidIntegral     = 0.f;
    float         m_pidLastError    = 0.f;

    // Jitter queue
    int           m_jitterWait      = 0;
    PathResult    m_pendingAction   {};

    // Hold timer (Robot / Cube variable release)
    float         m_holdTimer       = 0.f;
    float         m_holdTarget      = 0.f;
    bool          m_holding         = false;

    // Panic click state
    bool          m_panicTriggered  = false;
    float         m_panicTimer      = 0.f;

    // ── Background pathfinder ──
    std::thread               m_pathThread;
    std::atomic<bool>         m_pathRunning { false };
    std::mutex                m_pathMutex;
    std::vector<GameObject*>  m_safeObjects;   // snapshot for thread
    PathResult                m_threadResult  {};
    bool                      m_resultReady   = false;

    // ── RNG ──
    std::mt19937  m_rng;

    // ── Helpers ──
    void         scanObjects(PlayLayer* pl);
    PathResult   computeAction(PlayLayer* pl);
    void         applyPID(PlayLayer* pl);
    void         applyShipOscillation(PlayLayer* pl, float dt);
    bool         detectPanic(PlayLayer* pl);
    bool         isSafeClick(PlayLayer* pl);
    float        randomFloat(float lo, float hi);
    int          randomInt(int lo, int hi);
    void         startPathThread(PlayLayer* pl);
    void         joinPathThread();
    void         applyNervesSpam(PlayLayer* pl);
};
