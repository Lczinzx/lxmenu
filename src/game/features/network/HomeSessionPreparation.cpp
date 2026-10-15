#include "core/commands/LoopedCommand.hpp"
#include "game/gta/Network.hpp"
#include "game/gta/Natives.hpp"

namespace YimMenu::Features
{
	// Modified for lxmenu, 2026-10-14: observe the normal Social Club overlay.
	class HomeSessionPreparation : public LoopedCommand
	{
		bool m_WasOverlayOpen = false;

		void OnEnable() override
		{
			m_WasOverlayOpen = false;
		}

		void OnTick() override
		{
			const bool overlayOpen = HUD::IS_SOCIAL_CLUB_ACTIVE();
			const bool justOpened = overlayOpen && !m_WasOverlayOpen;
			// Record the edge before preparation, because preparation can yield.
			m_WasOverlayOpen = overlayOpen;
			if (justOpened)
			{
				// Preserve a legitimate menu transition that already started.
				if (SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("maintransition"_J) > 0
				    || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()) return;
				// Home is a new user intent. Old menu lookups/host targets must
				// not hijack the overlay's normal session selection later.
				Network::CancelPendingJoinRequests();
				Network::PrepareNormalFriendsSession();
			}
		}

	public:
		HomeSessionPreparation(std::string name, std::string label, std::string description) :
		    LoopedCommand(name, label, description)
		{
			m_State = true; // Construction only; saved preferences override this default.
		}
	};

	static HomeSessionPreparation _HomeSessionPreparation{"lxhomeprepare", "Preparar entrada pelo Home",
	    "Ao abrir o Social Club antes da transição, descarta pedidos antigos do menu e desativa busca exclusiva/entrada rápida uma vez. Preserva transições já iniciadas. Convites continuam pelo GTA; não corrige heartbeat nem garante permanência online."};
}
