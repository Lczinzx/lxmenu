#include "core/commands/LoopedCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "game/pointers/Pointers.hpp"
#include "game/backend/MatchmakingRegionState.hpp"

namespace YimMenu::Features
{
	static std::vector<std::pair<int, const char*>> g_RegionCodes = {
	    {0, "CIS"},
	    {1, "South America"},
	    {2, "US East"},
	    {3, "Europe"},
	    {4, "China"},
	    {5, "Australia"},
	    {6, "US West"},
	    {7, "Japan"},
	    {8, "Unknown"},
	};

	static ListCommand _SpoofedRegion{"mmregion", "Matchmaking Region", "Matchmaking region to spoof to", g_RegionCodes, 0};

	class SpoofMatchmakingRegion : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		virtual void OnEnable() override
		{
			g_MatchmakingRegionState.Begin(MatchmakingRegionState::Owner::SelectedRegion, *Pointers.RegionCode);
		}

		virtual void OnTick() override
		{
			g_MatchmakingRegionState.Write(MatchmakingRegionState::Owner::SelectedRegion, _SpoofedRegion.GetState(), *Pointers.RegionCode);
		}

		virtual void OnDisable() override
		{
			g_MatchmakingRegionState.End(MatchmakingRegionState::Owner::SelectedRegion, *Pointers.RegionCode);
		}
	};

	static SpoofMatchmakingRegion _SpoofMatchmakingRegion{"spoofmmregion", "Spoof Matchmaking Region", "Change the region you matchmake in to the specified value"};
}
