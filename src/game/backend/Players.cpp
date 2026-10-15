#include "Players.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/scripting/LuaManager.hpp"
#include "game/backend/SavedPlayers.hpp"
#include "game/pointers/Pointers.hpp"
#include "types/network/CNetGamePlayer.hpp"
#include "types/network/CNetworkPlayerMgr.hpp"
#include "types/network/rlGamerInfo.hpp"
#include <algorithm>
#include <cstring>

namespace YimMenu
{
	void Players::InitImpl()
	{
		for (std::uint8_t idx = 0; idx < 32; ++idx)
			if (const auto player = Pointers.GetNetPlayerFromPid(idx);
			    player && player->IsPhysical() && Pointers.NetworkPlayerMgr && *Pointers.NetworkPlayerMgr
			    && player == (*Pointers.NetworkPlayerMgr)->m_Players[idx]) OnPlayerJoin(player);
	}
	void Players::ShutdownImpl()
	{
		auto empty = std::make_shared<const PlayerInfoList>();
		std::lock_guard lock(m_Mutex);
		++m_Epoch; m_Selected = {}; m_Players.clear(); m_Snapshot = std::move(empty); m_NextRefresh = {};
		// A pending refresh owns its completion slot and cannot publish old data.
	}
	void Players::OnPlayerJoinImpl(CNetGamePlayer* player)
	{
		auto entry = std::make_shared<Entry>();
		{
			std::lock_guard lock(m_Mutex);
			if (!player || player->m_PlayerIndex >= 32 || !player->IsPhysical() || !player->m_PlayerInfo) return;
			entry->player = Player(player);
			entry->info.name = player->GetName() ? player->GetName() : "Invalid";
			entry->info.local = player->IsLocal(); entry->info.host = player->IsHost();
			const auto& platform = player->m_PlatformAccountId;
			switch (platform.m_Platform)
			{
			case PlatformAccountId::PLATFORM_XBOX:
				entry->info.platformLabel = "ID de usuário Xbox:"; entry->info.platformValue = std::to_string(platform.m_XboxUserId); break;
			case PlatformAccountId::PLATFORM_STEAM:
				entry->info.platformLabel = "ID Steam:"; entry->info.platformValue = std::to_string(platform.m_SteamId); break;
			case PlatformAccountId::PLATFORM_EPIC:
				entry->info.platformLabel = "ID da conta Epic:";
				entry->info.platformValue.assign(platform.m_EpicAccountId, strnlen(platform.m_EpicAccountId, sizeof(platform.m_EpicAccountId))); break;
			default: break;
			}
			if (const auto gamer = player->GetGamerInfo())
			{
				entry->info.identity.rid = gamer->m_GamerHandle.m_RockstarId;
				const auto& ip = gamer->m_ExternalAddress.m_IpAddress;
				entry->info.externalAddress = std::to_string(ip.m_Field1) + '.' + std::to_string(ip.m_Field2) + '.' + std::to_string(ip.m_Field3) + '.' + std::to_string(ip.m_Field4);
			}
			entry->info.identity.epoch = m_Epoch; entry->info.identity.generation = ++m_NextGeneration;
			entry->info.identity.slot = player->m_PlayerIndex;
			// AssignPhysicalIndex can move the same engine player to another slot.
			// Remove the old alias and invalidate every click from its generation.
			for (auto it = m_Players.begin(); it != m_Players.end();)
			{
				if (it->second->player.GetHandle() != player) { ++it; continue; }
				if (m_Selected == it->second->info.identity) m_Selected = {};
				it = m_Players.erase(it);
			}
			m_Players[player->m_PlayerIndex] = entry;
			if (m_Selected.slot == player->m_PlayerIndex) m_Selected = {};
			if (!m_Selected && entry->info.local) m_Selected = entry->info.identity;
			m_NextRefresh = {};
			PublishMembershipLocked();
		}
		SavedPlayers::OnPlayerJoin(entry->player);
		LuaManager::DispatchEvent(MenuEvent::PlayerJoin, [name = entry->info.name, slot = entry->info.identity.slot](lua_State* state) {
			lua_pushinteger(state, slot); lua_pushstring(state, name.c_str()); return 2;
		});
	}
	void Players::OnPlayerLeaveImpl(CNetGamePlayer* player)
	{
		std::string name;
		{
			std::lock_guard lock(m_Mutex);
			const auto it = std::ranges::find_if(m_Players, [player](const auto& item) { return item.second->player.GetHandle() == player; });
			if (it == m_Players.end()) return;
			name = it->second->info.name;
			if (m_Selected == it->second->info.identity) m_Selected = {};
			m_Players.erase(it); m_NextRefresh = {}; PublishMembershipLocked();
		}
		LuaManager::DispatchEvent(MenuEvent::PlayerLeave, [name = std::move(name)](lua_State* state) {
			lua_pushstring(state, name.c_str()); return 1;
		});
	}
	PlayerIdentity Players::GetSelectedIdentity()
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex); return self.m_Selected;
	}
	void Players::SetSelected(Player player)
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		for (const auto& [_, entry] : self.m_Players)
			if (entry->player.GetHandle() == player.GetHandle()) { self.m_Selected = entry->info.identity; return; }
		self.m_Selected = {};
	}
	void Players::SetSelected(std::uint8_t slot)
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		const auto it = self.m_Players.find(slot);
		self.m_Selected = it == self.m_Players.end() ? PlayerIdentity{} : it->second->info.identity;
	}
	void Players::SetSelected(const PlayerIdentity& identity)
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		const auto it = self.m_Players.find(identity.slot);
		if (it != self.m_Players.end() && it->second->info.identity == identity) self.m_Selected = identity;
	}
	Player Players::Resolve(const PlayerIdentity& identity)
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		const auto it = self.m_Players.find(identity.slot);
		if (it != self.m_Players.end() && it->second->info.identity == identity)
		{
			const auto player = it->second->player.GetHandle();
			if (player->m_PlayerIndex == identity.slot && player->IsPhysical() && player->m_PlayerInfo)
				if (const auto gamer = player->GetGamerInfo(); gamer && gamer->m_GamerHandle.m_RockstarId == identity.rid)
					return it->second->player;
		}
		return {};
	}
	std::unordered_map<std::uint8_t, Player> Players::GetPlayers()
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		std::unordered_map<std::uint8_t, Player> result; result.reserve(self.m_Players.size());
		for (const auto& [slot, entry] : self.m_Players) result.emplace(slot, entry->player);
		return result;
	}
	Player Players::GetByRID(std::uint64_t rid)
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		for (const auto& [_, entry] : self.m_Players)
			if (const auto gamer = entry->player.GetHandle()->GetGamerInfo(); gamer && gamer->m_GamerHandle.m_RockstarId == rid) return entry->player;
		return {};
	}
	Player Players::GetByHostToken(std::uint64_t token)
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		for (const auto& [_, entry] : self.m_Players)
			if (const auto gamer = entry->player.GetHandle()->GetGamerInfo(); gamer && gamer->m_HostToken == token) return entry->player;
		return {};
	}
	Player Players::GetByMessageId(int id)
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		for (const auto& [_, entry] : self.m_Players)
			if (entry->player.GetHandle()->m_MessageId == static_cast<std::uint32_t>(id)) return entry->player;
		return {};
	}
	std::shared_ptr<PlayerData> Players::GetPlayerData(CNetGamePlayer* player)
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex);
		for (const auto& [_, entry] : self.m_Players) if (entry->player.GetHandle() == player) return entry->data;
		return std::make_shared<PlayerData>();
	}
	Player Players::GetRandom()
	{
		const auto players = GetPlayers();
		return players.empty() ? Player{} : std::next(players.begin(), rand() % players.size())->second;
	}
	PlayerInfoListSnapshot Players::GetInfoSnapshot()
	{
		auto& self = GetInstance(); std::lock_guard lock(self.m_Mutex); return self.m_Snapshot;
	}
	void Players::PublishMembershipLocked()
	{
		auto snapshot = std::make_shared<PlayerInfoList>();
		snapshot->reserve(m_Players.size());
		for (const auto& [_, entry] : m_Players)
		{
			const auto old = std::ranges::find_if(*m_Snapshot, [&](const auto& info) { return info.identity == entry->info.identity; });
			snapshot->push_back(old == m_Snapshot->end() ? entry->info : *old);
		}
		std::ranges::sort(*snapshot, [](const auto& a, const auto& b) {
			return a.name == b.name ? a.identity.slot < b.identity.slot : a.name < b.name;
		});
		m_Snapshot = std::move(snapshot);
	}
	void Players::RequestInfoRefresh()
	{
		auto& self = GetInstance();
		{
			std::lock_guard lock(self.m_Mutex);
			if (self.m_RefreshQueued || std::chrono::steady_clock::now() < self.m_NextRefresh) return;
			self.m_RefreshQueued = true;
		}
		try { FiberPool::Push([] { GetInstance().RefreshInfoImpl(); }); }
		catch (...) { std::lock_guard lock(self.m_Mutex); self.m_RefreshQueued = false; }
	}
	void Players::RefreshInfoImpl()
	{
		try
		{
			auto result = std::make_shared<PlayerInfoList>();
			std::uint64_t epoch;
			{
				std::lock_guard lock(m_Mutex); epoch = m_Epoch; result->reserve(m_Players.size());
				for (const auto& [_, entry] : m_Players)
				{
					// Leave/Shutdown retire entries before original game destruction.
					// Only copy metadata here; no natives, callbacks or yields.
					if (const auto gamer = entry->player.GetHandle()->GetGamerInfo(); gamer && gamer->m_GamerHandle.m_RockstarId != entry->info.identity.rid)
					{
						if (m_Selected == entry->info.identity) m_Selected = {};
						entry->info.identity.rid = gamer->m_GamerHandle.m_RockstarId;
						entry->info.identity.generation = ++m_NextGeneration;
					}
					auto info = entry->info; info.host = entry->player.GetHandle()->IsHost();
					info.modder = entry->data->m_IsModder.load(); result->push_back(std::move(info));
				}
			}
			for (auto& info : *result) SamplePlayerInfo(info);
			std::ranges::sort(*result, [](const auto& a, const auto& b) {
				return a.name == b.name ? a.identity.slot < b.identity.slot : a.name < b.name;
			});
			std::lock_guard lock(m_Mutex);
			if (epoch == m_Epoch)
			{
				std::erase_if(*result, [&](const auto& info) {
					const auto it = m_Players.find(info.identity.slot);
					return it == m_Players.end() || it->second->info.identity != info.identity;
				});
				m_Snapshot = std::move(result);
				if (!m_Selected) for (const auto& info : *m_Snapshot) if (info.local) { m_Selected = info.identity; break; }
			}
			m_RefreshQueued = false; m_NextRefresh = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
		}
		catch (...) { std::lock_guard lock(m_Mutex); m_RefreshQueued = false; }
	}
}
