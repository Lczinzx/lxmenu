#pragma once
#include <cstdint>
#include <vector>

namespace YimMenu::VehiclePerformanceTest
{
    struct Write { int vehicle; float multiplier; };
    inline int ped = 7, vehicle = 10, pedModel = 123, vehicleModel = 456;
    inline bool pedExists = true, vehicleExists = true, pedType = true, vehicleType = true;
    inline bool pedDead = false, vehicleDead = false, dying = false, sitting = true, entering = false, exiting = false;
    inline bool validPedModel = true, validVehicleModel = true, pedNetworked = false, vehicleNetworked = false;
    inline bool pedControl = true, vehicleControl = true, driver = true, car = true, bike = false, quad = false;
    inline bool engine = true, accelerator = true, transition = false, switching = false;
    inline int reads = 0, pedReads = 0, vehicleReads = 0, vehicleModelReads = 0;
    inline int changePedAt = 0, changeVehicleAt = 0, changeModelAt = 0, persistentWrites = 0;
    inline int lifetimePersistentWrites = 0;
    inline float frameMultiplier = 1.0f;
    inline std::vector<Write> writes;
    inline void BeginFrame() { frameMultiplier = 1.0f; }
    inline void Reset()
    {
        ped = 7; vehicle = 10; pedModel = 123; vehicleModel = 456;
        pedExists = vehicleExists = pedType = vehicleType = sitting = validPedModel = validVehicleModel = true;
        pedControl = vehicleControl = driver = car = engine = accelerator = true;
        pedDead = vehicleDead = dying = entering = exiting = pedNetworked = vehicleNetworked = bike = quad = transition = switching = false;
        reads = pedReads = vehicleReads = vehicleModelReads = changePedAt = changeVehicleAt = changeModelAt = persistentWrites = 0;
        frameMultiplier = 1.0f; writes.clear();
    }
}
namespace NETWORK
{
    inline bool NETWORK_IS_IN_TRANSITION() { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::transition; }
    inline bool NETWORK_GET_ENTITY_IS_NETWORKED(int entity)
    {
        using namespace YimMenu::VehiclePerformanceTest; ++reads;
        return entity == ped ? pedNetworked : vehicleNetworked;
    }
    inline bool NETWORK_HAS_CONTROL_OF_ENTITY(int entity)
    {
        using namespace YimMenu::VehiclePerformanceTest; ++reads;
        return entity == ped ? pedControl : vehicleControl;
    }
}
namespace STREAMING
{
    inline bool IS_PLAYER_SWITCH_IN_PROGRESS() { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::switching; }
    inline bool IS_MODEL_A_PED(std::uint32_t) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::validPedModel; }
    inline bool IS_MODEL_A_VEHICLE(std::uint32_t) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::validVehicleModel; }
}
namespace PLAYER
{
    inline int PLAYER_PED_ID()
    {
        using namespace YimMenu::VehiclePerformanceTest; ++reads; ++pedReads;
        if (pedReads == changePedAt) ++ped;
        return ped;
    }
}
namespace ENTITY
{
    inline bool DOES_ENTITY_EXIST(int entity)
    {
        using namespace YimMenu::VehiclePerformanceTest; ++reads;
        return entity == ped ? pedExists : vehicleExists;
    }
    inline bool IS_ENTITY_A_PED(int) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::pedType; }
    inline bool IS_ENTITY_A_VEHICLE(int) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::vehicleType; }
    inline bool IS_ENTITY_DEAD(int entity, bool)
    {
        using namespace YimMenu::VehiclePerformanceTest; ++reads;
        return entity == ped ? pedDead : vehicleDead;
    }
    inline std::uint32_t GET_ENTITY_MODEL(int entity)
    {
        using namespace YimMenu::VehiclePerformanceTest; ++reads;
        if (entity == ped) return pedModel;
        ++vehicleModelReads;
        if (vehicleModelReads == changeModelAt) ++vehicleModel;
        return vehicleModel;
    }
}
namespace PED
{
    inline bool IS_PED_DEAD_OR_DYING(int, bool) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::dying; }
    inline bool IS_PED_SITTING_IN_ANY_VEHICLE(int) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::sitting; }
    inline bool IS_PED_GETTING_INTO_A_VEHICLE(int) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::entering; }
    inline bool IS_PED_JUMPING_OUT_OF_VEHICLE(int) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::exiting; }
    inline bool IS_PED_SITTING_IN_VEHICLE(int, int) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::sitting; }
    inline int GET_VEHICLE_PED_IS_IN(int, bool)
    {
        using namespace YimMenu::VehiclePerformanceTest; ++reads; ++vehicleReads;
        if (vehicleReads == changeVehicleAt) ++vehicle;
        return vehicle;
    }
}
namespace VEHICLE
{
    inline int GET_PED_IN_VEHICLE_SEAT(int, int, bool)
    {
        using namespace YimMenu::VehiclePerformanceTest; ++reads;
        return driver ? ped : ped + 10;
    }
    inline bool IS_THIS_MODEL_A_CAR(std::uint32_t) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::car; }
    inline bool IS_THIS_MODEL_A_BIKE(std::uint32_t) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::bike; }
    inline bool IS_THIS_MODEL_A_QUADBIKE(std::uint32_t) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::quad; }
    inline bool GET_IS_VEHICLE_ENGINE_RUNNING(int) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::engine; }
    inline void SET_VEHICLE_CHEAT_POWER_INCREASE(int vehicle, float multiplier)
    {
        YimMenu::VehiclePerformanceTest::writes.push_back({vehicle, multiplier});
        YimMenu::VehiclePerformanceTest::frameMultiplier = multiplier;
    }
    inline void SET_VEHICLE_MAX_SPEED(int, float) { ++YimMenu::VehiclePerformanceTest::persistentWrites; ++YimMenu::VehiclePerformanceTest::lifetimePersistentWrites; }
    inline void MODIFY_VEHICLE_TOP_SPEED(int, float) { ++YimMenu::VehiclePerformanceTest::persistentWrites; ++YimMenu::VehiclePerformanceTest::lifetimePersistentWrites; }
}
namespace PAD
{
    inline bool IS_CONTROL_PRESSED(int, int) { ++YimMenu::VehiclePerformanceTest::reads; return YimMenu::VehiclePerformanceTest::accelerator; }
}
