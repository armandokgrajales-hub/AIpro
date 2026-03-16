#pragma once
#include <random>

// All "human-feel" utilities live here to keep AIEngine clean.
class Humanizer {
public:
    explicit Humanizer(std::mt19937& rng) : m_rng(rng) {}

    // Click jitter: returns a frame offset in [1, windowSize-1)
    // windowSize = how many frames the action can be delayed safely
    int clickJitter(int windowSize);

    // Variable hold duration around a base value (±15%)
    float variableHold(float baseSeconds);

    // Small Y oscillation for Ship / Swing (-0.05 .. +0.05)
    float shipOscillation();

    // UFO rhythm: returns true if this is a "drop" tick
    bool ufoDropTick(float yVelocity);

    // Wave giro variation: adds ±rand to a 45° turn point
    float waveAngleVariation(float baseAngle);

    // Panic click: short duration ~30-80 ms
    float panicDuration();

    // Nerves spam: probability of a decorative click in last 10%
    bool nervesSpamTick(float percentComplete);

    // Dual stagger delay: 0 .. 60ms
    float dualStaggerDelay();

    // Portal re-orient delay already constant (PORTAL_REACT_DELAY)
    // but we add ±5 ms noise here
    float portalDelay();

    // Click sound offset: ±0..8 ms (informational, not applied here)
    float clickSoundOffset();

private:
    std::mt19937& m_rng;

    float randf(float lo, float hi);
    int   randi(int   lo, int   hi);
};
