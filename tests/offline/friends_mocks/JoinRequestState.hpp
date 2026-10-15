#pragma once
#include "FriendsTestState.hpp"
#include "game/gta/Network.hpp"
namespace YimMenu::FriendsTest { inline Network::JoinRequest requestGeneration{}; inline int cancellations{}; }
namespace YimMenu::Network
{
    inline JoinRequest BeginJoinRequest() { return ++FriendsTest::requestGeneration; }
    inline bool IsJoinRequestCurrent(JoinRequest request) { return request == FriendsTest::requestGeneration; }
    inline void CancelPendingJoinRequests() { ++FriendsTest::cancellations; (void)BeginJoinRequest(); }
    inline void JoinRockstarIdForRequest(std::uint64_t id, JoinRequest request) { if (IsJoinRequestCurrent(request)) JoinRockstarId(id); }
    inline void LaunchJoinTypeForRequest(JoinType type, JoinRequest request) { if (IsJoinRequestCurrent(request)) LaunchJoinType(type); }
}
