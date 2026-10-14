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
				Network::PrepareNormalFriendsSession();
		}

	public:
		HomeSessionPreparation(std::string name, std::string label, std::string description) :
		    LoopedCommand(name, label, description)
		{
			m_State = true; // Construction only; saved preferences override this default.
		}
	};

	static HomeSessionPreparation _HomeSessionPreparation{"lxhomeprepare", "Preparar entrada pelo Home",
	    "Ao abrir o Social Club, desativa busca exclusiva e entrada rápida uma vez. Preferências ficam salvas. Convites continuam pelo GTA. Não corrige heartbeat nem garante permanência online."};
}
