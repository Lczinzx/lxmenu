#include "core/commands/Command.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/gta/Network.hpp"
#include "game/gta/Natives.hpp"
#include <chrono>

// Modified for lxmenu, 2026-10-14: prepare normal hosted and joined friends sessions.
namespace YimMenu::Network
{
	bool PrepareNormalFriendsSession(JoinRequest* request)
	{
		if (SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("maintransition"_J) > 0
		    || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())
		{
			Notifications::Show("Sessão de amigos", "Aguarde a transição atual terminar.", NotificationType::Error);
			return false;
		}

		auto pool = Commands::GetCommand<BoolCommand>("cheaterpool"_J);
		auto fastJoin = Commands::GetCommand<BoolCommand>("fastjoin"_J);
		if (!pool || !fastJoin)
		{
			Notifications::Show("Sessão de amigos", "Não foi possível preparar a configuração de sessão.", NotificationType::Error);
			return false;
		}

		if (request) *request = BeginJoinRequest();
		pool->SetState(false);
		fastJoin->SetState(false);
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
		while (!pool->IsReady() || !fastJoin->IsReady())
		{
			if (std::chrono::steady_clock::now() >= deadline)
			{
				Notifications::Show("Sessão de amigos", "A configuração ainda não foi restaurada. Tente novamente.", NotificationType::Error);
				return false;
			}
			ScriptMgr::Yield();
		}

		if (pool->GetState() || fastJoin->GetState())
		{
			Notifications::Show("Sessão de amigos", "As opções mudaram durante o preparo. Nenhuma entrada foi iniciada.", NotificationType::Error);
			return false;
		}

		// A transition may have started while the command yielded.
		if (SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("maintransition"_J) > 0
		    || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())
		{
			Notifications::Show("Sessão de amigos", "Outra transição já começou.", NotificationType::Error);
			return false;
		}
		return true;
	}

	void JoinNormalFriend(std::uint64_t id)
	{
		if (!id)
		{
			Notifications::Show("Sessão de amigos", "Informe um ID Rockstar válido.", NotificationType::Error);
			return;
		}
		JoinRequest request{};
		if (PrepareNormalFriendsSession(&request) && IsJoinRequestCurrent(request))
			JoinRockstarIdForRequest(id, request);
	}
}

namespace YimMenu::Features
{
	class NormalFriendsSession : public Command
	{
		using Command::Command;
		void OnCall() override
		{
			Network::JoinRequest request{};
			if (Network::PrepareNormalFriendsSession(&request) && Network::IsJoinRequestCurrent(request))
				Network::LaunchJoinTypeForRequest(Network::JoinType::CLOSED_FRIENDS, request);
		}
	};
	static NormalFriendsSession _NormalFriendsSession{"lxfriendssession", "Criar sessão normal de amigos",
	    "Cria uma sessão fechada de amigos com busca exclusiva e entrada rápida desativadas. Essas preferências ficam salvas. Não corrige heartbeat nem garante estabilidade online."};
}
