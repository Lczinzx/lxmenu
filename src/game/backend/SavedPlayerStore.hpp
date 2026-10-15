#pragma once
#include "SavedPlayerData.hpp"
#include "core/frontend/SearchText.hpp"
#include <algorithm>
#include <cstdint>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

namespace YimMenu
{
    // Copies cross threads; no map iterator or pointer escapes the lock.
    class SavedPlayerStore
    {
    public:
        struct Record : SavedPlayerData { std::uint64_t generation{}; };
        using Records = std::unordered_map<std::uint64_t, Record>;
    private:
        mutable std::mutex m_Mutex;
        Records m_Records;
        std::uint64_t m_NextGeneration{};
    public:
        Records Snapshot() const { std::lock_guard lock(m_Mutex); return m_Records; }
        std::optional<Record> Find(std::uint64_t id) const
        {
            std::lock_guard lock(m_Mutex);
            if (auto it = m_Records.find(id); it != m_Records.end()) return it->second;
            return std::nullopt;
        }
        bool Add(std::uint64_t id, const SavedPlayerData& data)
        {
            std::lock_guard lock(m_Mutex);
            if (!id || m_Records.contains(id)) return false;
            Record record; static_cast<SavedPlayerData&>(record) = data;
            record.generation = ++m_NextGeneration;
            m_Records.emplace(id, std::move(record)); return true;
        }
        bool Edit(std::uint64_t id, std::uint64_t generation, const std::optional<std::string>& name, std::optional<bool> track)
        {
            std::lock_guard lock(m_Mutex);
            auto it = m_Records.find(id);
            if (it == m_Records.end() || it->second.generation != generation) return false;
            if (name) it->second.m_Name = *name;
            if (track) it->second.m_TrackPlayer = *track;
            return true;
        }
        bool ChangeId(std::uint64_t id, std::uint64_t replacement, std::uint64_t generation)
        {
            std::lock_guard lock(m_Mutex);
            auto it = m_Records.find(id);
            if (!replacement || it == m_Records.end() || it->second.generation != generation) return false;
            if (id == replacement) return true;
            if (m_Records.contains(replacement)) return false;
            auto copy = it->second; copy.generation = ++m_NextGeneration; copy.m_FetchedData.reset();
            m_Records.emplace(replacement, std::move(copy)); m_Records.erase(id); return true;
        }
        bool Remove(std::uint64_t id, std::uint64_t generation)
        {
            std::lock_guard lock(m_Mutex);
            auto it = m_Records.find(id);
            if (it == m_Records.end() || it->second.generation != generation) return false;
            m_Records.erase(it); return true;
        }
        std::optional<Record> UpdateFetched(std::uint64_t id, std::uint64_t generation, FetchedPlayerData data)
        {
            std::lock_guard lock(m_Mutex);
            auto it = m_Records.find(id);
            if (it == m_Records.end() || it->second.generation != generation) return std::nullopt;
            auto previous = it->second;
            if (!data.m_MissionName && previous.m_FetchedData && previous.m_FetchedData->m_MissionId == data.m_MissionId)
                data.m_MissionName = previous.m_FetchedData->m_MissionName;
            it->second.m_FetchedData = std::move(data); return previous;
        }
        std::optional<Record> RenameOnJoin(std::uint64_t id, const std::string& name)
        {
            std::lock_guard lock(m_Mutex);
            auto it = m_Records.find(id);
            if (it == m_Records.end()) return std::nullopt;
            auto previous = it->second; it->second.m_Name = name; return previous;
        }
    };
    inline std::vector<std::uint64_t> FilterSavedPlayers(const SavedPlayerStore::Records& records,
        const std::string& search, bool onlineOnly, bool trackedOnly)
    {
        std::vector<std::uint64_t> result;
        const auto rank = [](const SavedPlayerStore::Record& record) {
            if (!record.m_FetchedData || record.m_FetchedData->m_GameState == FetchedPlayerData::GameState::INVALID) return 2;
            return record.m_FetchedData->m_GameState == FetchedPlayerData::GameState::PUBLIC ? 0 : 1;
        };
        for (const auto& [id, record] : records)
            if ((!trackedOnly || record.m_TrackPlayer) && (!onlineOnly || rank(record) < 2)
                && (MatchesSearch(record.m_Name, search) || std::to_string(id).contains(search))) result.push_back(id);
        std::sort(result.begin(), result.end(), [&](auto lhs, auto rhs) {
            const auto& a = records.at(lhs); const auto& b = records.at(rhs);
            if (rank(a) != rank(b)) return rank(a) < rank(b);
            const auto na = NormalizeSearch(a.m_Name), nb = NormalizeSearch(b.m_Name);
            return na != nb ? na < nb : lhs < rhs;
        });
        return result;
    }
}
