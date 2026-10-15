#pragma once
#include "LocalTeleportTestState.hpp"
#include <cstddef>

namespace YimMenu
{
    class Entity
    {
    protected:
        int m_TestHandle = 0;
    public:
        Entity(int handle = 0) : m_TestHandle(handle) {}
        Entity(std::nullptr_t) {}
        int GetHandle() const { return LocalTeleportTest::Resolve(m_TestHandle); }
        bool IsValid() const
        {
            const auto state = LocalTeleportTest::Find(m_TestHandle);
            return state && state->exists;
        }
        operator bool() const { return IsValid(); }
        std::uint32_t GetModel() const
        {
            const auto state = LocalTeleportTest::Find(m_TestHandle);
            return state ? state->model : 0;
        }
        bool HasControl() const
        {
            const auto state = LocalTeleportTest::Find(m_TestHandle);
            return state && state->controlled;
        }
        rage::fvector3 GetPosition() const
        {
            if (LocalTeleportTest::throwPositionRead) throw std::runtime_error("simulated position read failure");
            const auto state = LocalTeleportTest::Find(m_TestHandle);
            return state ? state->position : rage::fvector3{};
        }
        float GetHeading() const
        {
            const auto state = LocalTeleportTest::Find(m_TestHandle);
            return state ? state->heading : 0;
        }
        void SetPosition(rage::fvector3 position)
        {
            ++LocalTeleportTest::positionWrites;
            auto state = LocalTeleportTest::Find(m_TestHandle);
            if (state && LocalTeleportTest::applyMoves) state->position = position;
        }
        void SetHeading(float heading)
        {
            ++LocalTeleportTest::headingWrites;
            auto state = LocalTeleportTest::Find(m_TestHandle);
            if (state && LocalTeleportTest::applyMoves) state->heading = heading;
        }
    };
}
