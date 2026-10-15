#pragma once
#include "Vehicle.hpp"

namespace YimMenu
{
    class Ped : public Entity
    {
    public:
        using Entity::Entity;
        Vehicle GetVehicle() const
        {
            const auto state = LocalTeleportTest::Find(m_TestHandle);
            return Vehicle(state ? state->vehicle : 0);
        }
        // The backend under test calls this delivery boundary from Repeat.
        // Native movement is simulated; capture/commit are tested directly.
        void TeleportTo(const rage::fvector3& position)
        {
            ++LocalTeleportTest::teleports;
            if (auto vehicle = GetVehicle()) vehicle.SetPosition(position);
            else SetPosition(position);
        }
    };
}
