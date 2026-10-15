#pragma once
#include <cstdint>
#include <vector>

namespace YimMenu::SurvivalTest
{
    struct Write { bool armor; int ped, value; };
    inline int ped = 7, player = 0, model = 123, health = 130, maximumHealth = 200, armor = 10, maximumArmor = 100;
    inline bool exists = true, isPed = true, dead = false, playerDead = false, dying = false, fatal = false;
    inline bool validModel = true, networked = false, control = true, transition = false, switching = false, online = false;
    inline bool applyWrites = true;
    inline int reads = 0, modelReads = 0, changeModelAt = 0, healExternallyAt = 0;
    inline std::vector<Write> writes;
    inline void Reset()
    {
        ped = 7; player = 0; model = 123; health = 130; maximumHealth = 200; armor = 10; maximumArmor = 100;
        exists = isPed = validModel = control = applyWrites = true;
        dead = playerDead = dying = fatal = networked = transition = switching = online = false;
        reads = modelReads = changeModelAt = healExternallyAt = 0;
        writes.clear();
    }
}
namespace PLAYER
{
    inline int PLAYER_ID() { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::player; }
    inline int PLAYER_PED_ID() { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::ped; }
    inline bool IS_PLAYER_DEAD(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::playerDead; }
    inline int GET_PLAYER_MAX_ARMOUR(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::maximumArmor; }
}
namespace NETWORK
{
    inline bool NETWORK_IS_IN_TRANSITION() { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::transition; }
    inline bool NETWORK_IS_SESSION_ACTIVE() { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::online; }
    inline bool NETWORK_IS_SESSION_STARTED() { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::online; }
    inline bool NETWORK_GET_ENTITY_IS_NETWORKED(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::networked; }
    inline bool NETWORK_HAS_CONTROL_OF_ENTITY(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::control; }
}
namespace STREAMING
{
    inline bool IS_PLAYER_SWITCH_IN_PROGRESS() { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::switching; }
    inline bool IS_MODEL_A_PED(std::uint32_t) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::validModel; }
}
namespace ENTITY
{
    inline bool DOES_ENTITY_EXIST(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::exists; }
    inline bool IS_ENTITY_A_PED(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::isPed; }
    inline bool IS_ENTITY_DEAD(int, bool) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::dead; }
    inline std::uint32_t GET_ENTITY_MODEL(int)
    {
        using namespace YimMenu::SurvivalTest;
        ++reads; ++modelReads;
        if (modelReads == changeModelAt) ++model;
        if (modelReads == healExternallyAt) { health = maximumHealth; armor = maximumArmor; }
        return model;
    }
    inline int GET_ENTITY_HEALTH(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::health; }
    inline int GET_ENTITY_MAX_HEALTH(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::maximumHealth; }
    inline void SET_ENTITY_HEALTH(int ped, int value, int, std::uint32_t)
    {
        YimMenu::SurvivalTest::writes.push_back({false, ped, value});
        if (YimMenu::SurvivalTest::applyWrites) YimMenu::SurvivalTest::health = value;
    }
}
namespace PED
{
    inline bool IS_PED_DEAD_OR_DYING(int, bool) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::dying; }
    inline bool IS_PED_FATALLY_INJURED(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::fatal; }
    inline int GET_PED_ARMOUR(int) { ++YimMenu::SurvivalTest::reads; return YimMenu::SurvivalTest::armor; }
    inline void SET_PED_ARMOUR(int ped, int value)
    {
        YimMenu::SurvivalTest::writes.push_back({true, ped, value});
        if (YimMenu::SurvivalTest::applyWrites) YimMenu::SurvivalTest::armor = value;
    }
}
