#include "Humanizer.h"
#include <cmath>

float Humanizer::randf(float lo, float hi) {
    std::uniform_real_distribution<float> d(lo, hi);
    return d(m_rng);
}

int Humanizer::randi(int lo, int hi) {
    std::uniform_int_distribution<int> d(lo, hi);
    return d(m_rng);
}

// ── Click Jitter ──────────────────────────────
// Never frame 0 (too bot-like), never last frame (risky).
// Pick from [1 .. windowSize-2].
int Humanizer::clickJitter(int windowSize) {
    if (windowSize <= 2) return 0;
    return randi(1, windowSize - 2);
}

// ── Variable Hold ─────────────────────────────
float Humanizer::variableHold(float baseSeconds) {
    float variation = baseSeconds * 0.15f;
    return baseSeconds + randf(-variation, variation);
}

// ── Ship Y Oscillation ────────────────────────
float Humanizer::shipOscillation() {
    return randf(-0.05f, 0.05f);
}

// ── UFO Drop Tick ─────────────────────────────
// Returns true when the UFO should stop pressing (let it fall a bit).
bool Humanizer::ufoDropTick(float yVelocity) {
    // Drop when going up fast — top players don't hold to ceiling
    return yVelocity > 8.f && randf(0.f, 1.f) < 0.35f;
}

// ── Wave Angle Variation ─────────────────────
float Humanizer::waveAngleVariation(float baseAngle) {
    return baseAngle + randf(-4.f, 4.f);
}

// ── Panic Duration ────────────────────────────
float Humanizer::panicDuration() {
    return randf(0.030f, 0.080f);  // 30–80 ms
}

// ── Nerves Spam ───────────────────────────────
bool Humanizer::nervesSpamTick(float percentComplete) {
    if (percentComplete < 0.90f) return false;
    float tension = (percentComplete - 0.90f) / 0.10f;  // 0..1 in last 10%
    float prob    = tension * 0.15f;                     // up to 15% chance/tick
    return randf(0.f, 1.f) < prob;
}

// ── Dual Stagger ─────────────────────────────
float Humanizer::dualStaggerDelay() {
    return randf(0.0f, 0.060f);  // 0–60 ms
}

// ── Portal Delay ─────────────────────────────
float Humanizer::portalDelay() {
    return 0.020f + randf(-0.005f, 0.005f);  // 15–25 ms
}

// ── Click Sound Offset ────────────────────────
float Humanizer::clickSoundOffset() {
    return randf(0.0f, 0.008f);  // 0–8 ms
}
