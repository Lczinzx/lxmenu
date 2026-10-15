#pragma once
#include "PlayerData.hpp"
#include "PlayerInfoSnapshot.hpp"
#include "game/gta/Player.hpp"
#include <chrono>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace YimMenu
{
	class Players
	{
		struct Entry
		{
			Player player;
			PlayerInfoSnapshot info;
			std::shared_ptr<PlayerData> data = std::make_shared<PlayerData>();
		};
		std::mutex m_Mutex;
		std::unordered_map<std::uint8_t, std::shared_ptr<Entry>> m_Players;
		PlayerIdentity m_Selected;
		std::uint64_t m_Epoch = 1, m_NextGeneration = 0;
		PlayerInfoListSnapshot m_Snapshot = std::make_shared<const PlayerInfoList>();
		bool m_RefreshQueued = false;
		std::chrono::steady_clock::time_point m_NextRefresh{};
	public:
		static void Init() { GetInstance().InitImpl(); }
		static void Shutdown() { GetInstance().ShutdownImpl(); }
		static void OnPlayerJoin(CNetGamePlayer* player) { GetInstance().OnPlayerJoinImpl(player); }
		static void OnPlayerLeave(CNetGamePlayer* player) { GetInstance().OnPlayerLeaveImpl(player); }
		static Player GetSelected() { return Resolve(GetSelectedIdentity()); }
		static PlayerIdentity GetSelectedIdentity();
		static void SetSelected(Player player);
		static void SetSelected(std::uint8_t slot);
		static void SetSelected(const PlayerIdentity& identity);
		static Player Resolve(const PlayerIdentity& identity);
		// The copied container is safe to iterate across leave/shutdown. Player
		// remains a non-owning game handle for legacy script-thread callers.
		static std::unordered_map<std::uint8_t, Player> GetPlayers();
		static Player GetByRID(std::uint64_t rid);
		static Player GetByHostToken(std::uint64_t token);
		static Player GetByMessageId(int id);
		static std::shared_ptr<PlayerData> GetPlayerData(CNetGamePlayer* player);
		static Player GetRandom();
		static PlayerInfoListSnapshot GetInfoSnapshot();
		static void RequestInfoRefresh();
	private:
		static Players& GetInstance() { static Players instance; return instance; }
		void InitImpl();
		void ShutdownImpl();
		void OnPlayerJoinImpl(CNetGamePlayer* player);
		void OnPlayerLeaveImpl(CNetGamePlayer* player);
		void RefreshInfoImpl();
		void PublishMembershipLocked();
	};
}
