#pragma once

namespace rage
{
	class rlSessionInfo;
}

namespace YimMenu::Network
{
	enum class JoinType
	{
		JOIN_PUBLIC,
		NEW_PUBLIC,
		CLOSED_CREW,
		CREW,
		CLOSED_FRIENDS = 6,
		FIND_FRIEND = 9,
		SOLO,
		INVITE_ONLY,
		JOIN_CREW,
		SC_TV,
		LEAVE_ONLINE = -1
	};

	void LaunchJoinType(JoinType to_launch);
	// Script-fiber API: a request owns its identity across every yielding phase.
	using JoinRequest = std::uint64_t;
	JoinRequest BeginJoinRequest();
	bool IsJoinRequestCurrent(JoinRequest request);
	void CancelPendingJoinRequests();
	void LaunchJoinTypeForRequest(JoinType to_launch, JoinRequest request);
	void JoinSessionInfo(rage::rlSessionInfo* info);
	void JoinRockstarId(std::uint64_t id);
	void JoinRockstarIdForRequest(std::uint64_t id, JoinRequest request);
	void JoinUsername(std::string_view name, bool normal_friend = true);
	bool PrepareNormalFriendsSession(JoinRequest* request = nullptr);
	void JoinNormalFriend(std::uint64_t id);
	std::optional<std::uint64_t> ResolveRockstarId(std::string_view name);
}
