#pragma once
#include "SavedPlayerStore.hpp"
#include "game/gta/Player.hpp"

namespace YimMenu
{
    class SavedPlayers
    {
        static constexpr auto PLAYERS_PER_BUCKET = 100;
        static constexpr auto AUTO_REFRESH_TIME = 3min;
        SavedPlayerStore m_Store;
        bool m_FetchingPlayerInfo = false; // Script fibers only.
        std::mutex m_SaveMutex;
        std::filesystem::path m_PlayersFile;
        std::chrono::system_clock::time_point m_LastPlayerInfoFetch;
        SavedPlayers();
        ~SavedPlayers();
        void UpdateFetchedData(SavedPlayerData& saved_data, const FetchedPlayerData& fetched_data);
        void RunScriptImpl();
        void FetchPlayerInfoImpl(bool tracked_only = false);
        void AddPlayerDataImpl(std::uint64_t id, std::string_view username);
        void LoadImpl();
        void SaveImpl();
        void OnPlayerJoinImpl(Player player);
        static SavedPlayers& GetInstance() { static SavedPlayers instance; return instance; }
    public:
        static void RunScript() { GetInstance().RunScriptImpl(); }
        static void FetchPlayerInfo(bool tracked_only = false) { GetInstance().FetchPlayerInfoImpl(tracked_only); }
        static std::optional<SavedPlayerStore::Record> GetPlayerData(std::uint64_t id) { return GetInstance().m_Store.Find(id); }
        static SavedPlayerStore::Records GetSavedPlayers() { return GetInstance().m_Store.Snapshot(); }
        static void AddPlayerData(std::uint64_t id, std::string_view username) { GetInstance().AddPlayerDataImpl(id, username); }
        static bool EditPlayer(std::uint64_t id, std::uint64_t generation, const std::optional<std::string>& name, std::optional<bool> track)
        { return GetInstance().m_Store.Edit(id, generation, name, track); }
        static bool UpdateRockstarId(std::uint64_t id, std::uint64_t replacement, std::uint64_t generation)
        {
            auto& self = GetInstance();
            if (!self.m_Store.ChangeId(id, replacement, generation)) return false;
            self.SaveImpl(); return true;
        }
        static bool RemovePlayerData(std::uint64_t id, std::uint64_t generation)
        {
            auto& self = GetInstance();
            if (!self.m_Store.Remove(id, generation)) return false;
            self.SaveImpl(); return true;
        }
        static void Save() { GetInstance().SaveImpl(); }
        static void OnPlayerJoin(Player player) { GetInstance().OnPlayerJoinImpl(player); }
    };
}
