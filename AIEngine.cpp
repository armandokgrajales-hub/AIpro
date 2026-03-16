#include "AIEngine.h"
#include "Humanizer.h"
#include "Pathfinder.h"
#include <cmath>
#include <algorithm>

// ── Constructor / Destructor ──────────────────
AIEngine::AIEngine()
    : m_rng(std::random_device{}())
{}

AIEngine::~AIEngine() {
    joinPathThread();
}

// ── Helpers ───────────────────────────────────
float AIEngine::randomFloat(float lo, float hi) {
    std::uniform_real_distribution<float> d(lo, hi);
    return d(m_rng);
}
int AIEngine::randomInt(int lo, int hi) {
    std::uniform_int_distribution<int> d(lo, hi);
    return d(m_rng);
}

void AIEngine::joinPathThread() {
    m_pathRunning = false;
    if (m_pathThread.joinable())
        m_pathThread.join();
}

// ── Level Ready ───────────────────────────────
// Called only after objects are confirmed loaded —
// prevents the secondary crash from reading uninitialized objects.
void AIEngine::onLevelReady(PlayLayer* pl) {
    if (!pl) return;
    if (!pl->m_objects || pl->m_objects->count() == 0) return; // guard

    m_levelReady     = true;
    m_levelLength    = pl->m_levelLength;
    m_physAccum      = 0.f;
    m_pidIntegral    = 0.f;
    m_pidLastError   = 0.f;
    m_portalDelay    = false;
    m_portalTimer    = 0.f;
    m_jitterWait     = 0;
    m_holding        = false;
    m_holdTimer      = 0.f;
    m_panicTriggered = false;
    m_resultReady    = false;
    m_attemptCount++;

    // Learning curve: first attempt allowed to fail earlier
    if (m_isFirstRun) {
        m_learningFailPct = randomFloat(0.15f, 0.40f);
    } else {
        // Each run gets further before "oops"
        m_learningFailPct = std::min(m_learningFailPct + randomFloat(0.10f, 0.20f), 1.10f);
    }

    // Start background scan immediately
    startPathThread(pl);
}

// ── Reset ─────────────────────────────────────
void AIEngine::reset() {
    joinPathThread();
    m_levelReady  = false;
    m_resultReady = false;
    m_safeObjects.clear();
    m_holding      = false;
    m_jitterWait   = 0;
    m_physAccum    = 0.f;
    m_isFirstRun   = false;
}

// ── Background path thread ────────────────────
void AIEngine::startPathThread(PlayLayer* pl) {
    joinPathThread();
    if (!pl || !pl->m_objects) return;

    float px = 0.f;
    if (pl->m_player1) px = pl->m_player1->getPositionX();

    // Snapshot objects on main thread (safe here, called from postUpdate)
    m_safeObjects = Pathfinder::buildWindow(pl, px);
    m_pathRunning = true;

    m_pathThread = std::thread([this]() {
        PathResult res{};
        // Heavy computation here (placeholder — real logic in computeAction)
        // Thread just refreshes the window cache every frame budget.
        {
            std::lock_guard<std::mutex> lock(m_pathMutex);
            m_threadResult = res;
            m_resultReady  = true;
        }
        m_pathRunning = false;
    });
}

// ── Main Tick ─────────────────────────────────
void AIEngine::tick(PlayLayer* pl, float dt) {
    if (!m_enabled || !m_levelReady || !pl) return;

    // ── Safety checks (crash prevention) ──
    if (!pl->m_player1)                    return;
    if (pl->m_player1->m_isDead)           { m_deathCount++; reset(); return; }
    if (pl->m_player1->m_hasFinishedLevel) return;

    // ── TPS lock: run logic at 240 TPS regardless of FPS ──
    m_physAccum += dt;
    bool doTick = false;
    while (m_physAccum >= m_physStep) {
        m_physAccum -= m_physStep;
        doTick = true;
    }
    if (!doTick) return;

    // ── Percent tracking ──
    float px = pl->m_player1->getPositionX();
    if (m_levelLength > 0.f)
        m_currentPercent = std::clamp((px / m_levelLength) * 100.f, 0.f, 100.f);

    // ── Portal delay ──
    if (m_portalDelay) {
        m_portalTimer -= m_physStep;
        if (m_portalTimer <= 0.f) m_portalDelay = false;
        return; // pause AI input during re-orient
    }

    // ── Jitter countdown ──
    if (m_jitterWait > 0) {
        m_jitterWait--;
        return;
    }

    // ── Grab latest window ──
    {
        std::lock_guard<std::mutex> lock(m_pathMutex);
        // Refresh on main thread for next tick
    }
    // Always re-scan on main thread (thread only pre-caches)
    m_safeObjects = Pathfinder::buildWindow(pl, px);

    // ── Compute action ──
    PathResult action = computeAction(pl);

    // ── Apply jitter ──
    if (action.jitterFrames > 0) {
        m_jitterWait    = action.jitterFrames;
        m_pendingAction = action;
        m_pendingAction.jitterFrames = 0;
        return;
    }

    // ── Hold timer (Robot/Cube variable release) ──
    if (m_holding) {
        m_holdTimer -= m_physStep;
        if (m_holdTimer <= 0.f) {
            m_holding = false;
            pl->m_player1->releaseButton(PlayerButton::Jump);
            if (pl->m_player2) pl->m_player2->releaseButton(PlayerButton::Jump);
        }
        return;
    }

    // ── Apply PID for Ship / Swing ──
    int mode = pl->m_player1->m_vehicleSize; // crude gamemode proxy
    bool isShipMode = pl->m_player1->m_isShip;
    bool isSwingMode = pl->m_player1->m_isSwing;

    if (isShipMode || isSwingMode) {
        applyPID(pl);
        applyShipOscillation(pl, m_physStep);
        return; // PID handles the press/release directly
    }

    // ── Panic click ──
    if (detectPanic(pl)) {
        Humanizer h(m_rng);
        pl->m_player1->pushButton(PlayerButton::Jump);
        m_holding     = true;
        m_holdTimer   = h.panicDuration();
        return;
    }

    // ── Nerves spam in last 10% ──
    applyNervesSpam(pl);

    // ── Normal action ──
    if (action.shouldPress) {
        pl->m_player1->pushButton(PlayerButton::Jump);

        // Dual stagger: p2 slightly delayed
        if (pl->m_player2 && m_dualStagger <= 0.f) {
            Humanizer h(m_rng);
            m_dualStagger = h.dualStaggerDelay();
        }

        Humanizer h(m_rng);
        if (action.holdDuration > 0.f) {
            m_holding   = true;
            m_holdTimer = h.variableHold(action.holdDuration);
        } else {
            // Tap — release next tick
            pl->m_player1->releaseButton(PlayerButton::Jump);
        }
    }

    // ── Dual stagger countdown ──
    if (pl->m_player2 && m_dualStagger > 0.f) {
        m_dualStagger -= m_physStep;
        if (m_dualStagger <= 0.f) {
            pl->m_player2->pushButton(PlayerButton::Jump);
            pl->m_player2->releaseButton(PlayerButton::Jump);
        }
    }
}

// ── Compute Action ────────────────────────────
PathResult AIEngine::computeAction(PlayLayer* pl) {
    PathResult res{};
    if (!pl || !pl->m_player1) return res;

    float px = pl->m_player1->getPositionX();
    float py = pl->m_player1->getPositionY();

    // Learning curve: deliberately skip input before learningFailPct
    if (m_isFirstRun && m_currentPercent / 100.f < m_learningFailPct) {
        // Skip — let the player "fail" naturally at that percent
        return res;
    }

    // UFO mode
    if (pl->m_player1->m_isBird) {
        Humanizer h(m_rng);
        float vy = pl->m_player1->m_yVelocity;
        if (h.ufoDropTick(vy)) {
            res.shouldRelease = true;
        } else {
            auto hazard = Pathfinder::nextHazard(m_safeObjects, px, py);
            if (hazard.has_value()) {
                res.shouldPress  = true;
                res.jitterFrames = h.clickJitter(4);
            }
        }
        return res;
    }

    // Dash orb check
    auto orb = Pathfinder::nextOrb(m_safeObjects, px);
    if (orb.has_value()) {
        float ox = (*orb)->getPositionX();
        bool pathClear = Pathfinder::isDashPathClear(m_safeObjects, px, py, ox + 200.f);
        int id = (*orb)->m_objectID;
        bool isDash = (id == 1751 || id == 1752);
        if (isDash) {
            res.shouldPress = pathClear;
            if (!pathClear) res.shouldRelease = true;
            return res;
        }
    }

    // Hazard avoidance — general
    auto hazard = Pathfinder::nextHazard(m_safeObjects, px, py);
    if (hazard.has_value()) {
        Humanizer h(m_rng);
        res.shouldPress  = true;
        res.holdDuration = 0.12f;  // base hold
        res.jitterFrames = h.clickJitter(5);
        return res;
    }

    // Safe click — human reflex on open space
    if (isSafeClick(pl)) {
        Humanizer h(m_rng);
        if (randomFloat(0.f, 1.f) < 0.04f) { // 4% chance decorative click
            res.shouldPress  = true;
            res.holdDuration = h.variableHold(0.08f);
        }
    }

    return res;
}

// ── PID Ship / Swing ──────────────────────────
void AIEngine::applyPID(PlayLayer* pl) {
    if (!pl || !pl->m_player1) return;

    // Swing: only act when velocity crosses threshold
    if (pl->m_player1->m_isSwing) {
        float vy = pl->m_player1->m_yVelocity;
        if (std::abs(vy) < SWING_VEL_THRESHOLD) return;
    }

    float py      = pl->m_player1->getPositionY();
    float targetY = 0.f; // computed from safe corridor

    // Find safe corridor center
    auto hazard = Pathfinder::nextHazard(m_safeObjects,
        pl->m_player1->getPositionX(), py);
    if (hazard.has_value()) {
        float hy = (*hazard)->getPositionY();
        // Target midway between current Y and hazard Y
        targetY = py + (hy - py) * 0.5f;
    } else {
        targetY = py; // hold altitude
    }

    float error    = targetY - py;
    m_pidIntegral += error * m_physStep;
    float deriv    = (error - m_pidLastError) / m_physStep;
    float output   = PID_KP * error + PID_KI * m_pidIntegral + PID_KD * deriv;
    m_pidLastError = error;

    if (output > 0.5f) {
        pl->m_player1->pushButton(PlayerButton::Jump);
    } else {
        pl->m_player1->releaseButton(PlayerButton::Jump);
    }
}

// ── Ship Y Oscillation ────────────────────────
void AIEngine::applyShipOscillation(PlayLayer* pl, float /*dt*/) {
    if (!pl || !pl->m_player1) return;
    Humanizer h(m_rng);
    // Nudge velocity slightly — cosmetic wobble only
    pl->m_player1->m_yVelocity += h.shipOscillation();
}

// ── Panic Detection ───────────────────────────
bool AIEngine::detectPanic(PlayLayer* pl) {
    if (!pl || !pl->m_player1) return false;
    float px = pl->m_player1->getPositionX();
    float py = pl->m_player1->getPositionY();

    auto hazard = Pathfinder::nextHazard(m_safeObjects, px, py);
    if (!hazard.has_value()) return false;

    float dist = (*hazard)->getPositionX() - px;
    // "Sudden" = hazard closer than 80 units
    return dist < 80.f && !m_panicTriggered;
}

// ── Safe Click Zone ───────────────────────────
bool AIEngine::isSafeClick(PlayLayer* pl) {
    if (!pl || !pl->m_player1) return false;
    float px = pl->m_player1->getPositionX();
    float py = pl->m_player1->getPositionY();
    // Safe if no hazard within 300 units
    auto hazard = Pathfinder::nextHazard(m_safeObjects, px, py);
    if (!hazard.has_value()) return true;
    return ((*hazard)->getPositionX() - px) > 300.f;
}

// ── Nerves Spam ───────────────────────────────
void AIEngine::applyNervesSpam(PlayLayer* pl) {
    if (!pl || !pl->m_player1) return;
    Humanizer h(m_rng);
    if (h.nervesSpamTick(m_currentPercent / 100.f)) {
        // Tap only if we're in a truly safe zone to avoid self-sabotage
        if (isSafeClick(pl)) {
            pl->m_player1->pushButton(PlayerButton::Jump);
            pl->m_player1->releaseButton(PlayerButton::Jump);
        }
    }
}
