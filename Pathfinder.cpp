#include "Pathfinder.h"
#include <algorithm>

// ── Object filtering ──────────────────────────
static bool isTriggerOnly(GameObject* obj) {
    if (!obj) return true;
    int id = obj->m_objectID;
    // Trigger IDs in GD 2.2: color(29,30,104,105,221,717,718,899,900,915),
    // move(901), rotate(1346), pulse(1006), alpha(1007), spawn(1268),
    // stop(1616), animate(1585), touch(1595), particles(2065), etc.
    static const int kTriggerIDs[] = {
        29,30,104,105,221,717,718,899,900,901,915,1006,1007,
        1268,1346,1585,1595,1616,2065,2903,2904,3600,3601,3602,
        3603,3604,3605,3606,3607,3608,3609,3610,3660,3661,3662
    };
    for (int tid : kTriggerIDs) {
        if (id == tid) return true;
    }
    return false;
}

bool isPhysicsRelevant(GameObject* obj) {
    if (!obj)               return false;
    if (isTriggerOnly(obj)) return false;
    // Objects with no hitbox radius are decorative
    if (obj->m_objectRadius <= 0.f) return false;
    return true;
}

ObjCategory categorizeObject(GameObject* obj) {
    if (!obj) return ObjCategory::Other;
    int id = obj->m_objectID;

    // Orbs: 36(yellow), 84(pink), 141(red), 1022(blue), 1333(green),
    //       1704(black), 1751(dash yellow), 1752(dash magenta), etc.
    static const int kOrbIDs[] = {
        36, 84, 141, 1022, 1333, 1704, 1751, 1752
    };
    for (int oid : kOrbIDs) if (id == oid) return ObjCategory::Orb;

    // Portals: gravity 10/11, size 101/99, mirror 45/46, speed 200..202,
    //          gamemode portals 12,13,47,111,660,745,1331,etc.
    static const int kPortalIDs[] = {
        10,11,12,13,45,46,47,99,101,111,200,201,202,
        660,745,1331,1468,1625,1626
    };
    for (int pid : kPortalIDs) if (id == pid) return ObjCategory::Portal;

    // Trigger-only (no physics)
    if (isTriggerOnly(obj)) return ObjCategory::Trigger;

    // Hazard fallback: spikes, saws, etc. are not in the above lists
    // and have a hitbox — treat as hazard.
    return ObjCategory::Hazard;
}

// ── Window builder ────────────────────────────
std::vector<GameObject*> Pathfinder::buildWindow(PlayLayer* pl, float playerX) {
    std::vector<GameObject*> result;
    if (!pl) return result;

    auto* objects = pl->m_objects;
    if (!objects) return result;

    float lo = playerX - SCAN_WINDOW_BEHIND;
    float hi = playerX + SCAN_WINDOW_AHEAD;

    result.reserve(256);
    for (int i = 0; i < static_cast<int>(objects->count()); ++i) {
        auto* obj = static_cast<GameObject*>(objects->objectAtIndex(i));
        if (!isPhysicsRelevant(obj)) continue;
        float ox = obj->getPositionX();
        if (ox >= lo && ox <= hi) {
            result.push_back(obj);
        }
    }

    std::sort(result.begin(), result.end(), [](GameObject* a, GameObject* b) {
        return a->getPositionX() < b->getPositionX();
    });

    return result;
}

// ── Next hazard ───────────────────────────────
std::optional<GameObject*> Pathfinder::nextHazard(
    const std::vector<GameObject*>& objects,
    float playerX, float /*playerY*/)
{
    for (auto* obj : objects) {
        if (!obj) continue;
        if (obj->getPositionX() <= playerX) continue;
        ObjCategory cat = categorizeObject(obj);
        if (cat == ObjCategory::Hazard) return obj;
    }
    return std::nullopt;
}

// ── Next orb ─────────────────────────────────
std::optional<GameObject*> Pathfinder::nextOrb(
    const std::vector<GameObject*>& objects,
    float playerX)
{
    for (auto* obj : objects) {
        if (!obj) continue;
        if (obj->getPositionX() <= playerX) continue;
        if (categorizeObject(obj) == ObjCategory::Orb) return obj;
    }
    return std::nullopt;
}

// ── Dash path clear ───────────────────────────
bool Pathfinder::isDashPathClear(
    const std::vector<GameObject*>& objects,
    float fromX, float fromY, float toX)
{
    constexpr float tolerance = 30.f;
    for (auto* obj : objects) {
        if (!obj) continue;
        float ox = obj->getPositionX();
        if (ox <= fromX || ox >= toX) continue;
        if (categorizeObject(obj) != ObjCategory::Hazard) continue;
        float oy = obj->getPositionY();
        if (std::abs(oy - fromY) < tolerance) return false;
    }
    return true;
}
