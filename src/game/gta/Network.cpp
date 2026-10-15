#include "Network.hpp"
#include "AccountName.hpp"
#include <utility>
#include "core/backend/ScriptMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/NativeHooks.hpp"
#include "game/gta/Natives.hpp"
#include "game/gta/ScriptGlobal.hpp"
#include "game/gta/ScriptFunction.hpp"
#include "game/pointers/Pointers.hpp"
#include "types/rage/atArray.hpp"
#include "types/network/rlSessionInfo.hpp"
#include "types/network/rlSessionByGamerHandleTaskResult.hpp"
#include "types/network/rlTaskStatus.hpp"
#include "types/socialclub/rlQueryAccountsResult.hpp"
#include "types/socialclub/rlGetAvatarsContext.hpp"
#include "types/socialclub/rlScTaskStatus.hpp"

namespace YimMenu::Network
{
	namespace
	{
		std::optional<rage::rlSessionInfo> s_SessionToJoin;
		std::uint64_t s_JoinRequest = 0;

		std::uint64_t NewJoinRequest()
		{
			s_SessionToJoin.reset();
			return ++s_JoinRequest;
		}

		void ShowTransitionFailure()
		{
			Notifications::Show("Entrada na sessão", "Não foi possível iniciar a transição. Aguarde o jogo carregar e tente novamente.", NotificationType::Error);
		}

		bool RequestJoinType(JoinType to_launch, std::uint64_t request)
		{
			static ScriptFunction sendToClouds("shop_controller"_J, ScriptPointer("SendToClouds", "2D 00 02 00 00 72 5D ? ? ? 72"));
			static ScriptGlobal join_type_global(1575048);

			if (request != s_JoinRequest || !sendToClouds.TryCall()) return false;
			if (request != s_JoinRequest || !join_type_global.CanAccess()) return false;
			*join_type_global.As<JoinType*>() = to_launch;
			return true;
		}

		bool CanStartSpecificJoin()
		{
			if (SCRIPT::GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH("maintransition"_J) > 0 || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS())
			{
				Notifications::Show("Entrada na sess\u00e3o", "J\u00e1 existe uma transi\u00e7\u00e3o em andamento", NotificationType::Error);
				return false;
			}
			return true;
		}

		void QueueSpecificJoin(const rage::rlSessionInfo& info, std::uint64_t request)
		{
			static const bool hook_initialized = [] {
				NativeHooks::AddHook("maintransition"_J, NativeIndex::NETWORK_SESSION_HOST, [](rage::scrNativeCallContext* ctx) {
					// Consume first: an old callback must not erase a newer request.
					auto target = std::exchange(s_SessionToJoin, std::nullopt);
					if (!target)
					{
						NativeInvoker::GetNativeHandler(NativeIndex::NETWORK_SESSION_HOST)(ctx);
						return;
					}
					if (!Pointers.JoinSessionByInfo(*Pointers.NetworkSession, &*target, 1, 1 | 2, nullptr, 0))
					{
						Notifications::Show("Entrada na sess\u00e3o", "N\u00e3o foi poss\u00edvel entrar na sess\u00e3o", NotificationType::Error);
						NativeInvoker::GetNativeHandler(NativeIndex::NETWORK_SESSION_HOST)(ctx);
					}
					else ctx->SetReturnValue(TRUE);
				});
				return true;
			}();

			s_SessionToJoin = info;
			if (!RequestJoinType(JoinType::NEW_PUBLIC, request) && request == s_JoinRequest)
			{
				s_SessionToJoin.reset();
				ShowTransitionFailure();
			}
		}
	}

	void LaunchJoinType(JoinType to_launch)
	{
		LaunchJoinTypeForRequest(to_launch, BeginJoinRequest());
	}

	JoinRequest BeginJoinRequest() { return NewJoinRequest(); }
	bool IsJoinRequestCurrent(JoinRequest request) { return request == s_JoinRequest; }
	void CancelPendingJoinRequests() { (void)NewJoinRequest(); }

	void LaunchJoinTypeForRequest(JoinType to_launch, JoinRequest request)
	{
		if (!IsJoinRequestCurrent(request)) return;
		if (!RequestJoinType(to_launch, request) && request == s_JoinRequest)
			ShowTransitionFailure();
	}

	void JoinSessionInfo(rage::rlSessionInfo* info)
	{
		if (!info || !CanStartSpecificJoin()) return;
		QueueSpecificJoin(*info, NewJoinRequest());
	}

	void JoinRockstarId(std::uint64_t id)
	{
		if (!CanStartSpecificJoin()) return;
		JoinRockstarIdForRequest(id, BeginJoinRequest());
	}

	void JoinRockstarIdForRequest(std::uint64_t id, JoinRequest request)
	{
		if (!IsJoinRequestCurrent(request) || !CanStartSpecificJoin()) return;
		rage::rlSessionByGamerTaskResult result{};
		rage::rlTaskStatus status{};
		rage::rlGamerHandle handle(id);
		bool success = false;

		if (Pointers.GetSessionByGamerHandle(0, &handle, 1, &result, 1, &success, &status))
		{
			while (status.m_Status == 1)
				ScriptMgr::Yield();

			// Finish the asynchronous task before releasing its stack storage, even
			// when a later request has superseded it. Ignore only its stale result.
			if (request != s_JoinRequest) return;
			if (status.m_Status == 3 && success)
			{
				if (CanStartSpecificJoin()) QueueSpecificJoin(result.m_SessionInfo, request);
			}
			else
			{
				Notifications::Show("Entrada na sess\u00e3o", "N\u00e3o foi poss\u00edvel obter dados da sess\u00e3o pelo ID Rockstar", NotificationType::Error);
				return;
			}
		}
		else
		{
			Notifications::Show("Entrada na sess\u00e3o", "N\u00e3o foi poss\u00edvel obter dados da sess\u00e3o pelo ID Rockstar", NotificationType::Error);
			return;
		}
	}

	void JoinUsername(std::string_view name, bool normal_friend)
	{
		if (!CanStartSpecificJoin()) return;
		// Own the text even if the caller changes its input buffer during Yield.
		const std::string username(name);
		const auto request = BeginJoinRequest();
		const auto rid = ResolveRockstarId(username);
		if (!IsJoinRequestCurrent(request)) return;
		if (!rid || !*rid)
		{
			Notifications::Show("Entrada na sessão", "Não foi possível obter o ID Rockstar pelo nome de usuário", NotificationType::Error);
			return;
		}
		if (normal_friend && !PrepareNormalFriendsSession()) return;
		if (IsJoinRequestCurrent(request)) JoinRockstarIdForRequest(*rid, request);
	}

	std::optional<std::uint64_t> ResolveRockstarId(std::string_view name)
	{
		if (!Pointers.GetAvatars)
			return std::nullopt;

		// these are probably too large to keep on the stack
		auto results = std::make_unique<rage::rlGetAvatarsResults>();
		auto players = std::make_unique<rage::rlGetAvatarsPlayerList>();

		rage::rlGetAvatarsContext context{};

		if (!CopyAccountName(players->m_PlayerNames[0], name)) return std::nullopt;
		players->m_NumEntries = 1;

		context.m_Type = rage::rlGetAvatarsContext::Type::BY_NICKNAME;
		context.m_AvatarSize = rage::rlGetAvatarsContext::AvatarSize::SMALL; // we don't need the avatars, but you gotta give it something
		context.m_Result = results.get();

		if (Pointers.GetAvatars(&context, players.get()))
		{
			while (context.m_Status.m_Status == 1)
			{
				ScriptMgr::Yield();
			}

			if (context.m_Status.m_Status == 3 && results->m_NumResults == 1)
			{
				return results->m_Results[0].m_RockstarId;
			}
		}

		return std::nullopt;
	}
}
