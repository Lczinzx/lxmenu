#pragma once
#include "types/rage/vector.hpp"
#include <cstdint>
#include <stdexcept>
#include <unordered_map>

namespace YimMenu::LocalTeleportTest
{
    inline constexpr int SelfSentinel = -1000;
    struct EntityState
    {
        std::uint32_t model = 100;
        rage::fvector3 position{};
        float heading = 90;
        int vehicle = 0;
        bool exists = true, dead = false, controlled = true;
    };
    inline std::unordered_map<int, EntityState> entities;
    inline int selfPed = 1, realPed = 1;
    inline bool sessionActive = false, sessionStarted = false, transitioning = false, switching = false;
    inline bool applyMoves = true, throwPositionRead = false;
    inline int positionWrites = 0, headingWrites = 0, collisionRequests = 0, teleports = 0;
    inline int localPedReads = 0, nativeReads = 0;
    inline int Resolve(int handle) { return handle == SelfSentinel ? selfPed : handle; }
    inline EntityState* Find(int handle)
    {
        const auto found = entities.find(Resolve(handle));
        return found == entities.end() ? nullptr : &found->second;
    }
    inline void Reset()
    {
        entities.clear();
        entities.emplace(1, EntityState{101, {0, 0, 0}, 90});
        entities.emplace(2, EntityState{102, {20, 0, 0}, 180});
        entities.emplace(10, EntityState{110, {0, 0, 0}, 90});
        entities.emplace(11, EntityState{111, {10, 0, 0}, 180});
        selfPed = realPed = 1;
        sessionActive = sessionStarted = transitioning = switching = false;
        applyMoves = true; throwPositionRead = false;
        positionWrites = headingWrites = collisionRequests = teleports = localPedReads = nativeReads = 0;
    }
}
