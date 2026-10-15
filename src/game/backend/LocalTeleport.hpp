#pragma once
#include "TeleportHistory.hpp"
#include "types/rage/vector.hpp"

namespace YimMenu
{
    class Ped;
    namespace LocalTeleport
    {
        std::optional<TeleportHistory::Entry> Capture(Ped& ped, const rage::fvector3& destination) noexcept;
        void Commit(const std::optional<TeleportHistory::Entry>& entry) noexcept;
        bool Undo();
        bool Repeat();
        void Clear();
    }
}
