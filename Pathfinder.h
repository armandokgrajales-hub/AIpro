#pragma once
#include <Geode/Geode.hpp>
#include <optional>
#include <vector>
#include "AIEngine.h"

using namespace geode::prelude;

class Pathfinder {
public:
    // Returns the next physically-relevant hazard/orb ahead of playerX
    // within the scan window.  Returns nullopt if none found.
    static std::optional<GameObject*> nextHazard(
        const std::vector<GameObject*>& objects,
        float playerX,
        float playerY
    );

    static std::optional<GameObject*> nextOrb(
        const std::vector<GameObject*>& objects,
        float playerX
    );

    // Collect objects in window [playerX - behind, playerX + ahead]
    // Filters out triggers and non-physics objects for CPU savings.
    static std::vector<GameObject*> buildWindow(
        PlayLayer* pl,
        float playerX
    );

    // Detect if a dash orb path is clear ahead
    static bool isDashPathClear(
        const std::vector<GameObject*>& objects,
        float fromX,
        float fromY,
        float toX
    );
};
