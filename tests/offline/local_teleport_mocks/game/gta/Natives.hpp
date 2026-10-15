#pragma once
#include "LocalTeleportTestState.hpp"

namespace NETWORK
{
    inline bool NETWORK_IS_SESSION_ACTIVE() { ++YimMenu::LocalTeleportTest::nativeReads; return YimMenu::LocalTeleportTest::sessionActive; }
    inline bool NETWORK_IS_SESSION_STARTED() { ++YimMenu::LocalTeleportTest::nativeReads; return YimMenu::LocalTeleportTest::sessionStarted; }
    inline bool NETWORK_IS_IN_TRANSITION() { ++YimMenu::LocalTeleportTest::nativeReads; return YimMenu::LocalTeleportTest::transitioning; }
}
namespace STREAMING
{
    inline bool IS_PLAYER_SWITCH_IN_PROGRESS() { ++YimMenu::LocalTeleportTest::nativeReads; return YimMenu::LocalTeleportTest::switching; }
    inline void REQUEST_COLLISION_AT_COORD(float, float, float) { ++YimMenu::LocalTeleportTest::collisionRequests; }
}
namespace PLAYER
{
    inline int PLAYER_PED_ID() { ++YimMenu::LocalTeleportTest::localPedReads; return YimMenu::LocalTeleportTest::realPed; }
}
namespace ENTITY
{
    inline bool IS_ENTITY_DEAD(int entity, bool)
    {
        ++YimMenu::LocalTeleportTest::nativeReads;
        const auto state = YimMenu::LocalTeleportTest::Find(entity);
        return !state || state->dead;
    }
    inline bool DOES_ENTITY_EXIST(int entity)
    {
        ++YimMenu::LocalTeleportTest::nativeReads;
        const auto state = YimMenu::LocalTeleportTest::Find(entity);
        return state && state->exists;
    }
}
