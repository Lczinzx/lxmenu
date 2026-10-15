#include "CustomMatchmaking.hpp"
#include "core/util/Joaat.hpp"
#include "types/network/MatchmakingId.hpp"
#include "types/network/rlSessionDetail.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "game/hooks/Hooks.hpp"
#include "core/hooking/DetourHook.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/ScriptMgr.hpp"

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

	static std::vector<std::pair<int, const char*>> g_LanguageTypes = {
	    {0, "English"},
	    {1, "French"},
	    {2, "German"},
	    {3, "Italian"},
	    {4, "Spanish (Spain)"},
	    {5, "Portuguese (Brazil)"},
	    {6, "Polish"},
	    {7, "Russian"},
	    {8, "Korean"},
	    {9, "Chinese (Traditional)"},
	    {10, "Japanese"},
	    {11, "Spanish (Mexico)"},
	    {12, "Chinese (Simplified)"},
	};

	BoolCommand _SpoofRegionType{
	    "mmspoofregiontype",
	    "Spoof Region Type",
	    "Spoofs the region type of the session"};
	ListCommand _RegionType{
	    "mmregiontype",
	    "Region Type",
	    "The region to spoof the session to",
		g_RegionCodes};

	BoolCommand _SpoofLanguage{
	    "mmspooflanguage",
	    "Spoof Language",
	    "Spoofs the session language"};
	ListCommand _Language{
	    "mmlanguage",
	    "Language",
	    "The language to spoof the session to",
	    g_LanguageTypes};

	BoolCommand _SpoofPlayerCount{
	    "mmspoofplayercount",
	    "Spoof Player Count",
	    "Spoofs the session player count"};
	IntCommand _PlayerCount{
	    "mmplayercount",
	    "Player Count",
	    "The player count to spoof the session to",
	    1,
	    32,
	    25};

	BoolCommand _MultiplexSession{
	    "mmmultiplexsession",
	    "Multiplex Session",
	    "Makes your session much more visible to other players by hosting multiple instances of it. High values may fill your session in seconds. Use at your own risk"};
	IntCommand _MultiplexCount{
	    "mmmultiplexsessioncount",
	    "Multiplex Session Count",
	    "The number of sessions to advertise for matchmaking",
	    2,
	    7,
	    5};
}

namespace YimMenu
{
	static std::uint32_t GetIdHash(MatchmakingId* id)
	{
		return Joaat(id->m_data1);
	}

	static void PatchMatchmakingAttrs(MatchmakingAttributes* attrs)
	{
		if (Features::_SpoofRegionType.GetState())
		{
			attrs->m_ParamValues[4] = Features::_RegionType.GetState();
		}

		if (Features::_SpoofLanguage.GetState())
		{
			attrs->m_ParamValues[3] = Features::_Language.GetState();
		}

		if (Features::_SpoofPlayerCount.GetState())
		{
			attrs->m_ParamValues[2] = Features::_PlayerCount.GetState();
		}
	}

	CustomMatchmaking::CustomMatchmaking()
	{

	}

	bool CustomMatchmaking::OnAdvertiseImpl(int& num_slots, int& available_slots, rage::rlSessionInfo* info, MatchmakingAttributes* attrs, MatchmakingId* id, rage::rlTaskStatus* status)
	{
		PatchMatchmakingAttrs(attrs);

		if (!Features::_MultiplexSession.GetState())
			return true; // let the default game code run

		if (status->m_Status)
			return false;

		status->m_Status = 1; // set task in progress

		auto num_slots_copy = num_slots;
		auto available_slots_copy = available_slots;
		FiberPool::Push([this, num_slots_copy, available_slots_copy, info, attrs, id, status] {
			rage::rlTaskStatus first_advert_status;
			if (!BaseHook::Get<Hooks::Matchmaking::MatchmakingAdvertise, DetourHook<decltype(&Hooks::Matchmaking::MatchmakingAdvertise)>>()->Original()(0, num_slots_copy, available_slots_copy, attrs, -1, info, id, &first_advert_status))
			{
				LOGF(WARNING, "OnAdvertiseImpl(): MatchmakingAdvertise returned false for the initial advertisement");
				status->m_Status = 2;
				return;
			}

			while (first_advert_status.m_Status == 1)
				ScriptMgr::Yield();

			if (first_advert_status.m_Status == 2)
			{
				LOGF(WARNING, "OnAdvertiseImpl(): MatchmakingAdvertise failed for the initial advertisement with code {}", status->m_ErrorCode);
				status->m_Status = 2;
				return;
			}

			auto id_hash = GetIdHash(id);

			auto multiplex = std::make_shared<MultiplexedSession>();
			{
				std::lock_guard lock(m_MultiplexedMutex);
				// Preserve an existing active group if the game advertises it again.
				auto [it, _] = m_MultiplexedSessions.emplace(id_hash, multiplex);
				multiplex = it->second;
			}
			// The game may release its inputs as soon as status reports success.
			// Every additional task owns its own input snapshot until it completes.
			auto info_copy = *info;
			auto attrs_copy = *attrs;
			const auto additional_count = Features::_MultiplexCount.GetState() - 1;
			
			// create the multiplexed sessions
			for (int i = 0; i < additional_count; i++)
			{
				FiberPool::Push([this, num_slots_copy, available_slots_copy, info_copy, attrs_copy, multiplex, i]() mutable {
					{
						std::lock_guard lock(m_MultiplexedMutex);
						if (!multiplex->m_Active) return;
					}
					rage::rlTaskStatus additional_advert_status;
					MatchmakingId additional_id{};

					if (!BaseHook::Get<Hooks::Matchmaking::MatchmakingAdvertise, DetourHook<decltype(&Hooks::Matchmaking::MatchmakingAdvertise)>>()->Original()(0, num_slots_copy, available_slots_copy, &attrs_copy, -1, &info_copy, &additional_id, &additional_advert_status))
					{
						LOGF(WARNING, "OnAdvertiseImpl(): MatchmakingAdvertise returned false for additional advertisement {}", i);
						return;
					}

					while (additional_advert_status.m_Status == 1)
						ScriptMgr::Yield();

					if (additional_advert_status.m_Status == 2)
					{
						LOGF(WARNING, "OnAdvertiseImpl(): MatchmakingAdvertise failed for the additional advertisement {} with code {}", i, additional_advert_status.m_ErrorCode);
						return;
					}

					{
						std::lock_guard lock(m_MultiplexedMutex);
						if (multiplex->m_Active)
						{
							multiplex->m_Advertisements.push_back(additional_id);
							return;
						}
					}
					// Its host was removed while the asynchronous advertisement ran.
					// Do not leak the completed result or attach it to a newer host.
					BaseHook::Get<Hooks::Matchmaking::MatchmakingUnadvertise, DetourHook<decltype(&Hooks::Matchmaking::MatchmakingUnadvertise)>>()->Original()(0, &additional_id, nullptr);
				});
			}

			status->m_Status = 3; // signal success to game
		});

		return false; // we're handling the request now
	}

	void CustomMatchmaking::OnUpdateImpl(int& num_slots, int& available_slots, rage::rlSessionInfo* info, MatchmakingAttributes* attrs, MatchmakingId* id)
	{
		PatchMatchmakingAttrs(attrs);
		auto hash = GetIdHash(id);

		std::shared_ptr<MultiplexedSession> multiplex;
		std::vector<MatchmakingId> sessions;
		{
			std::lock_guard lock(m_MultiplexedMutex);
			if (auto it = m_MultiplexedSessions.find(hash); it != m_MultiplexedSessions.end())
			{
				multiplex = it->second;
				sessions = multiplex->m_Advertisements;
			}
		}
		for (auto& session : sessions)
		{
			FiberPool::Push([this, session, num_slots_copy = num_slots, available_slots_copy = available_slots, info_copy = *info, attrs_copy = *attrs, multiplex]() mutable {
				{
					std::lock_guard lock(m_MultiplexedMutex);
					if (!multiplex->m_Active) return;
				}
				BaseHook::Get<Hooks::Matchmaking::MatchmakingUpdate, DetourHook<decltype(&Hooks::Matchmaking::MatchmakingUpdate)>>()->Original()(0, &session, num_slots_copy, available_slots_copy, &info_copy, &attrs_copy, nullptr);
			});
		}
	}

	bool CustomMatchmaking::OnUnadvertiseImpl(MatchmakingId* id)
	{
		auto hash = GetIdHash(id);

		std::vector<MatchmakingId> sessions;
		{
			std::lock_guard lock(m_MultiplexedMutex);
			// Retire the generation before scheduling cleanup, so pending jobs can
			// never repopulate this group or block a later ordinary unadvertise.
			if (auto it = m_MultiplexedSessions.find(hash); it != m_MultiplexedSessions.end())
			{
				it->second->m_Active = false;
				sessions = std::move(it->second->m_Advertisements);
				m_MultiplexedSessions.erase(it);
			}
			else
			{
				// Preserve the existing protection for additional advertisements
				// only while their host is still active.
				for (auto& [_, multiplex] : m_MultiplexedSessions)
				{
					for (auto& session : multiplex->m_Advertisements)
						if (GetIdHash(&session) == hash) return false;
				}
			}
		}
		for (auto& session : sessions)
		{
			FiberPool::Push([session]() mutable {
				BaseHook::Get<Hooks::Matchmaking::MatchmakingUnadvertise, DetourHook<decltype(&Hooks::Matchmaking::MatchmakingUnadvertise)>>()->Original()(0, &session, nullptr);
			});
		}
		return true; 
	}

	void CustomMatchmaking::OnSendSessionDetailResponseImpl(rage::rlSessionDetailMsg* message)
	{
		PatchMatchmakingAttrs(&message->m_Detail.m_SessionConfig.m_MatchmakingAttributes);

		if (Features::_SpoofPlayerCount.GetState())
		{
			message->m_Detail.m_PlayerCount = Features::_PlayerCount.GetState();
			message->m_Detail.m_SpectatorCount = 0;
		}
	}
}
