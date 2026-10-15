#include "core/commands/LoopedCommand.hpp"
#include "core/hooking/DetourHook.hpp"
#include "game/hooks/Hooks.hpp"
#include "game/pointers/Pointers.hpp"
#include "game/backend/MatchmakingRegionState.hpp"

namespace YimMenu::Features
{
	class CheaterPool : public LoopedCommand
	{
		using LoopedCommand::LoopedCommand;

		virtual void OnEnable() override
		{
			Pointers.SetJoinRequestPoolTypePatch->Apply();
			Pointers.HandleJoinRequestIgnorePoolPatch->Apply();
			g_MatchmakingRegionState.Begin(MatchmakingRegionState::Owner::CompatiblePool, *Pointers.RegionCode);
		}

		virtual void OnTick() override
		{
			g_MatchmakingRegionState.Write(MatchmakingRegionState::Owner::CompatiblePool, 0, *Pointers.RegionCode);
		}

		virtual void OnDisable() override
		{
			Pointers.SetJoinRequestPoolTypePatch->Restore();
			Pointers.HandleJoinRequestIgnorePoolPatch->Restore();
			g_MatchmakingRegionState.End(MatchmakingRegionState::Owner::CompatiblePool, *Pointers.RegionCode);
		}
	};

	// Keep the normal session pool unless the user explicitly chooses compatible-only matchmaking.
	static CheaterPool _CheaterPool{"cheaterpool", "Join YimMenu-only Sessions", "Matchmaking will put you into sessions with other YimMenu users."};
}

namespace YimMenu::Hooks
{
	int Network::GetPoolType()
	{
		if (YimMenu::Features::_CheaterPool.GetState())
			return 1;

		return BaseHook::Get<Network::GetPoolType, DetourHook<decltype(&Network::GetPoolType)>>()->Original()();
	}
}
