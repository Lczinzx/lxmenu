#include "SavedPlayers.hpp"
#include "SavedPlayersFetchScope.hpp"
#include "PresenceSnapshot.hpp"
#include "core/settings/JsonArchive.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/Command.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/backend/PlayerData.hpp"
#include "game/pointers/Pointers.hpp"
#include "types/socialclub/rlQueryPresenceAttributesContext.hpp"
#include "types/socialclub/rlScGamerHandle.hpp"
#include "types/socialclub/rlScTaskStatus.hpp"

namespace YimMenu::Features
{
	static BoolCommand _AutoUpdateEnabled{"playerdbautoupdate", "Player Database Auto Update", "Automatically updates tracked player status every 3 minutes. This is required for tracking notifications to work", true};
	static BoolCommand _PlayerTracking{"playerdbnotify", "Tracking Notifications", "Notifies you when the state of a player you track changes", true};
	static BoolCommand _NotifyWhenJoinable{"playerdbnotifywhenjoinable", "Notify When Joinable", "Notifies you when a tracked player becomes joinable", true};
	static BoolCommand _NotifyWhenUnjoinable{"playerdbnotifywhenunjoinable", "Notify When Unjoinable", "Notifies you when a tracked player becomes unjoinable", true};
	static BoolCommand _NotifyWhenOnline{"playerdbnotifywhenonline", "Notify When Online", "Notifies you when a tracked player goes online", true};
	static BoolCommand _NotifyWhenOffline{"playerdbnotifywhenoffline", "Notify When Offline", "Notifies you when a tracked player goes offline", true};
	static BoolCommand _NotifyOnSessionTypeChange{"playerdbnotifyonseschange", "Notify On Session Type Change", "Notifies you when a tracked player's session type changes"};
	static BoolCommand _NotifyOnMissionChange{"playerdbnotifyonmischange", "Notify On Mission Change", "Notifies you when a tracked player joins or leaves a mission"};
	static BoolCommand _NotifyOnTransitionChange{"playerdbnotifyonjoblobby", "Notify On Job Lobby Change", "Notifies you when a tracked player joins or leaves a job lobby"};

	class UpdateSavedPlayersNow : public Command
	{
		using Command::Command;

		virtual void OnCall() override
		{
			SavedPlayers::FetchPlayerInfo();
		}
	};

	UpdateSavedPlayersNow _UpdateSavedPlayersNow{"playerdbupdatenow", "Update Saved Players Now", "Force-updates all saved players"};
}

namespace YimMenu
{
	static bool IsInJoinableSession(FetchedPlayerData::GameState state)
	{
		return state == FetchedPlayerData::GameState::PUBLIC;
	}

	static bool IsValidSessionType(FetchedPlayerData::GameState state)
	{
		return state > FetchedPlayerData::GameState::INVALID && state < FetchedPlayerData::GameState::MAX;
	}

	SavedPlayers::SavedPlayers() :
	    m_FetchingPlayerInfo(false),
	    m_PlayersFile(FileMgr::GetProjectFile("./saved_players.json").Path())
	{
		LoadImpl();
	}

	SavedPlayers::~SavedPlayers()
	{
	}

	void SavedPlayers::UpdateFetchedData(SavedPlayerData& saved_data, const FetchedPlayerData& fetched_data)
	{
		if (!saved_data.m_FetchedData || !Features::_PlayerTracking.GetState() || !saved_data.m_TrackPlayer)
		{
			saved_data.m_FetchedData = fetched_data;
			return;
		}

		if (saved_data.m_FetchedData->m_GameState != FetchedPlayerData::GameState::INVALID && fetched_data.m_GameState == FetchedPlayerData::GameState::INVALID && Features::_NotifyWhenOffline.GetState())
		{
			Notifications::Show("Acompanhamento de jogadores", std::format("{} ficou offline", saved_data.m_Name));
		}
		else if (!IsInJoinableSession(saved_data.m_FetchedData->m_GameState) && IsInJoinableSession(fetched_data.m_GameState) && Features::_NotifyWhenJoinable.GetState())
		{
			Notifications::Show("Acompanhamento de jogadores", std::format("Agora \u00e9 poss\u00edvel entrar na sess\u00e3o de {}", saved_data.m_Name));
		}
		else if (saved_data.m_FetchedData->m_GameState == FetchedPlayerData::GameState::INVALID && fetched_data.m_GameState != FetchedPlayerData::GameState::INVALID && Features::_NotifyWhenOnline.GetState())
		{
			Notifications::Show("Acompanhamento de jogadores", std::format("{} ficou online", saved_data.m_Name));
		}
		else if (IsInJoinableSession(saved_data.m_FetchedData->m_GameState) && !IsInJoinableSession(fetched_data.m_GameState) && Features::_NotifyWhenUnjoinable.GetState())
		{
			Notifications::Show("Acompanhamento de jogadores", std::format("N\u00e3o \u00e9 mais poss\u00edvel entrar na sess\u00e3o de {}", saved_data.m_Name));
		}

		if (IsValidSessionType(saved_data.m_FetchedData->m_GameState) && IsValidSessionType(fetched_data.m_GameState)
		    && saved_data.m_FetchedData->m_GameState != fetched_data.m_GameState && Features::_NotifyOnSessionTypeChange.GetState())
		{
			Notifications::Show("Acompanhamento de jogadores", std::format("{} est\u00e1 em uma sess\u00e3o do tipo {}", saved_data.m_Name, FetchedPlayerData::GameStateToString(fetched_data.m_GameState)));
		}

		if (Features::_NotifyOnMissionChange.GetState())
		{
			if (saved_data.m_FetchedData->m_MissionType != FetchedPlayerData::MissionType::NONE && fetched_data.m_MissionType == FetchedPlayerData::MissionType::NONE)
			{
				Notifications::Show("Acompanhamento de jogadores", std::format("{} saiu de {}", saved_data.m_Name, FetchedPlayerData::MissionTypeToString(saved_data.m_FetchedData->m_MissionType)));
			}
			else if (fetched_data.m_MissionType != FetchedPlayerData::MissionType::NONE && fetched_data.m_MissionType != saved_data.m_FetchedData->m_MissionType)
			{
				Notifications::Show("Acompanhamento de jogadores", std::format("{} entrou em {}", saved_data.m_Name, FetchedPlayerData::MissionTypeToString(fetched_data.m_MissionType)));
			}
		}

		if (Features::_NotifyOnTransitionChange.GetState())
		{
			if (saved_data.m_FetchedData->m_InTransition && !fetched_data.m_InTransition)
			{
				if (fetched_data.m_HostOfTransition)
				{
					Notifications::Show("Acompanhamento de jogadores", std::format("{} criou uma sala de atividade", saved_data.m_Name));
				}
				else
				{
					Notifications::Show("Acompanhamento de jogadores", std::format("{} entrou em uma sala de atividade", saved_data.m_Name));
				}
			}
			else if ((!saved_data.m_FetchedData->m_InTransition && fetched_data.m_InTransition)
			    && (!Features::_NotifyOnMissionChange.GetState() || (fetched_data.m_MissionType == saved_data.m_FetchedData->m_MissionType)))
			{
				Notifications::Show("Acompanhamento de jogadores", std::format("{} saiu da sala de atividade", saved_data.m_Name));
			}
		}

		// TODO: session host tracking

		saved_data.m_FetchedData = fetched_data;
	}

	void SavedPlayers::RunScriptImpl()
	{
		while (g_Running)
		{
			if (Features::_AutoUpdateEnabled.GetState() && std::chrono::system_clock::now() - m_LastPlayerInfoFetch > AUTO_REFRESH_TIME && Pointers.GetPresenceAttributes)
			{
				FetchPlayerInfo(true);
				m_LastPlayerInfoFetch = std::chrono::system_clock::now();
			}
			ScriptMgr::Yield();
		}
	}

	void SavedPlayers::FetchPlayerInfoImpl(bool tracked_only)
	{
		SavedPlayersFetchScope fetching(m_FetchingPlayerInfo);
		if (!fetching)
			return;

		if (!Pointers.GetPresenceAttributes)
		{
			LOG(WARNING) << "Socialclub.dll not loaded, cannot fetch player info";
			return;
		}

		std::vector<std::vector<rage::rlScGamerHandle>> player_buckets;
		int current_bucket_idx = 0;

		if (!tracked_only)
			player_buckets.reserve(1 + (current_bucket_idx / PLAYERS_PER_BUCKET));

		const auto players = m_Store.Snapshot();
		for (const auto& player : players)
		{
			if (!tracked_only || player.second.m_TrackPlayer)
			{
				if (player_buckets.size() <= current_bucket_idx / PLAYERS_PER_BUCKET)
				{
					std::vector<rage::rlScGamerHandle> new_bucket;
					new_bucket.reserve(PLAYERS_PER_BUCKET);
					player_buckets.push_back(std::move(new_bucket));
				}

				player_buckets[current_bucket_idx / PLAYERS_PER_BUCKET].push_back(rage::rlScGamerHandle(player.first));
				current_bucket_idx++;
			}
		}

		// setup base context first
		static std::array base_contexts = {
		    rage::rlQueryPresenceAttributesContext("gstype", rage::rlQueryPresenceAttributesContext::Type::INT, -1),           // 0
		    rage::rlQueryPresenceAttributesContext("gsinfo", rage::rlQueryPresenceAttributesContext::Type::STRING, ""),        // 1
		    rage::rlQueryPresenceAttributesContext("sctv", rage::rlQueryPresenceAttributesContext::Type::INT, 0ull),           // 2
		    rage::rlQueryPresenceAttributesContext("gshost", rage::rlQueryPresenceAttributesContext::Type::INT, 0ull),         // 3
		    rage::rlQueryPresenceAttributesContext("trinfo", rage::rlQueryPresenceAttributesContext::Type::STRING, ""),        // 4
		    rage::rlQueryPresenceAttributesContext("trhost", rage::rlQueryPresenceAttributesContext::Type::INT, 0ull),         // 5
		    rage::rlQueryPresenceAttributesContext("mp_mis_str", rage::rlQueryPresenceAttributesContext::Type::STRING, ""),    // 6
		    rage::rlQueryPresenceAttributesContext("mp_mis_id", rage::rlQueryPresenceAttributesContext::Type::STRING, ""),     // 7
		    rage::rlQueryPresenceAttributesContext("mp_curr_gamemode", rage::rlQueryPresenceAttributesContext::Type::INT, -1), // 8
		};

		for (auto& bucket : player_buckets)
		{
			rage::rlQueryPresenceAttributesContext contexts[PLAYERS_PER_BUCKET][base_contexts.size()];
			rage::rlQueryPresenceAttributesContext* context_ptrs[PLAYERS_PER_BUCKET];

			for (int i = 0; i < bucket.size(); i++)
			{
				memcpy(contexts[i], base_contexts.data(), sizeof(contexts[i]));
				context_ptrs[i] = contexts[i];
			}

			rage::rlScTaskStatus status{};

			if (Pointers.GetPresenceAttributes(0, bucket.data(), bucket.size(), context_ptrs, base_contexts.size(), &status))
			{
				while (status.m_Status == 1)
					ScriptMgr::Yield();

				if (status.m_Status == 3)
				{
					for (int i = 0; i < bucket.size(); i++)
					{
						const auto id = bucket[i].m_RockstarId;
                        const auto token = players.at(id).generation;
                        const auto data = DecodePresence(contexts[i]);
                        if (auto previous = m_Store.UpdateFetched(id, token, data))
                            UpdateFetchedData(*previous, data); // Notifications outside the store lock.

					}
				}
			}
			else
			{
				// failed, do something here?
				LOG(WARNING) << "Failed to start get presence attributes task";
			}

		}
	}

    void SavedPlayers::AddPlayerDataImpl(std::uint64_t id, std::string_view username)
    {
        SavedPlayerData data; data.m_Name = username;
        if (m_Store.Add(id, data)) SaveImpl();
    }

	void SavedPlayers::LoadImpl()
	{
		if (std::filesystem::exists(m_PlayersFile))
		{
			try
			{
				const auto json = JsonArchive::Read(m_PlayersFile);
                std::vector<std::pair<std::uint64_t, SavedPlayerData>> staged;

				for (auto& [key, val] : json.items())
				{
					if (key.empty() || key.find_first_not_of("0123456789") != std::string::npos)
                        throw std::invalid_argument("ID Rockstar inválido");
                    const auto rid = std::stoull(key);
                    if (!rid) throw std::invalid_argument("ID Rockstar inválido");
					SavedPlayerData data = val;

					staged.emplace_back(rid, std::move(data));
				}
                for (const auto& [rid, data] : staged) m_Store.Add(rid, data);
			}
			catch (const std::exception& e)
			{
				LOGF(WARNING, "Failed to load saved players: {}", e.what());
			}
		}
	}

    void SavedPlayers::SaveImpl()
    {
        // Serialize writers before taking the snapshot, so a late write cannot
        // replace a newer saved file. No game call or Yield holds either lock.
        std::lock_guard writeLock(m_SaveMutex);
        try
        {
            auto json = nlohmann::json::object();
            for (const auto& [rid, data] : m_Store.Snapshot())
                json[std::to_string(rid)] = static_cast<const SavedPlayerData&>(data);
            JsonArchive::WriteWithBackup(m_PlayersFile, json);
        }
        catch (const std::exception& e) { LOGF(WARNING, "Failed to save saved players: {}", e.what()); }
    }

    void SavedPlayers::OnPlayerJoinImpl(Player player)
    {
        const auto rid = player.GetRID();
        const std::string name = player.GetName();
        if (const auto previous = m_Store.RenameOnJoin(rid, name))
        {
            player.GetData()->m_IsModder = previous->m_IsModder;
            if (previous->m_Name != name) SaveImpl();
        }
    }
}
