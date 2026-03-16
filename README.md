# ProAI — Geometry Dash 2.2074 Mod

**Frame-perfect AI that humanizes inputs to mimic a pro 360Hz player.**

[![Build ProAI](https://github.com/armandokgrajales/ProAI/actions/workflows/build.yml/badge.svg)](https://github.com/armandokgrajales/ProAI/actions/workflows/build.yml)

## Features

### Block 1 — Humanization
| Feature | Details |
|---|---|
| Click Jitter | Randomly delays input 1–3 frames within a safe window |
| Ship Micro-wobble | ±0.05 Y oscillation for organic flight |
| Variable Hold | Robot/Cube hold duration varies ±15% |
| Nerves Spam | Decorative clicks increase in last 10% of level |
| Learning Curve | First attempt "fails" early; each run reaches further |
| Safe Clicks | 4% chance of decorative tap in open spaces |
| UFO Rhythm | Stops pressing when vertical speed is high; lets it fall |
| Wave Variation | ±4° angle randomness at turn points |
| Portal Delay | 15–25 ms re-orient pause after gravity/mirror portals |
| Dual Stagger | P2 input offset 0–60 ms from P1 |
| PID Ship/Swing | Smooth stabilization instead of binary on/off |
| Panic Click | 30–80 ms tap when hazard appears within 80 units |
| Dash Orb Logic | Holds only when path is clear |

### Block 2 — Stability
| Feature | Details |
|---|---|
| Crash Guard | `m_isDead` / `m_hasFinishedLevel` check every tick |
| Object-ready Guard | AI never reads level before `m_objects->count() > 0` |
| Scan Window | Only reads objects ±500/2000 units from player |
| TPS Lock | Logic runs at 240 TPS regardless of FPS |
| resetLevel() cleanup | All AI state cleared on each new attempt |
| Swing threshold | Only flips gravity when `|yVelocity| > 5` |
| Trigger filter | Cosmetic objects skipped entirely |
| `std::optional` | `nextHazard()` never dereferences null |
| Safe destructor | `onQuit()` frees all buffers |
| GitHub Actions | Geode SDK cached; builds Windows x64 RelWithDebInfo |

## Controls

| Key | Action |
|---|---|
| `F1` | Toggle ProAI on/off |

## Building

```bash
git clone https://github.com/armandokgrajales/ProAI
cd ProAI
set GEODE_SDK=C:\path\to\geode-sdk
cmake -B build -A x64 -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --config RelWithDebInfo
```

## Requirements
- Geometry Dash **2.2074**
- Geode **4.10.2**
- Windows x64
