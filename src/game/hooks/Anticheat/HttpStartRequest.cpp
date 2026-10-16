#include "common.hpp"
#include "core/hooking/DetourHook.hpp"
#include "game/hooks/Hooks.hpp"


namespace YimMenu::Hooks
{
	void Anticheat::HttpStartRequest(void* request)
	{
		// HTTP objects belong to the game. Preserve its endpoint and request
		// storage, including transaction requests; do not redirect to 0.0.0.0.
		return BaseHook::Get<Anticheat::HttpStartRequest, DetourHook<decltype(&Anticheat::HttpStartRequest)>>()->Original()(request);
	}
}
