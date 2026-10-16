#pragma once
#include "types/network/rlGamerInfo.hpp"
namespace YimMenu
{
    struct FriendsDiagnosticPlayer
    {
        bool IsValid() const { return false; }
        rage::rlGamerInfo* GetGamerInfo() { return nullptr; }
    };
    struct Self { static FriendsDiagnosticPlayer GetPlayer() { return {}; } };
}
