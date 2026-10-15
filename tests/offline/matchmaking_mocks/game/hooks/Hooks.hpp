#pragma once
#include <cstdint>
#include "types/network/MatchmakingAttributes.hpp"
#include "types/network/MatchmakingId.hpp"
#include "types/network/rlSessionInfo.hpp"
#include "types/network/rlTaskStatus.hpp"
namespace YimMenu::Hooks
{
	struct Matchmaking
	{
		static bool MatchmakingAdvertise(int, int, int, MatchmakingAttributes*, std::uint64_t, rage::rlSessionInfo*, MatchmakingId*, rage::rlTaskStatus*);
		static bool MatchmakingUpdate(int, MatchmakingId*, int, int, rage::rlSessionInfo*, MatchmakingAttributes*, rage::rlTaskStatus*);
		static bool MatchmakingUnadvertise(int, MatchmakingId*, rage::rlTaskStatus*);
	};
}
