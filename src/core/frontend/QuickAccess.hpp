#pragma once
#include "core/settings/IStateSerializer.hpp"
#include <mutex>
#include <atomic>
#include <algorithm>

namespace YimMenu
{
    // Persistent IDs only: never retain command pointers across Lua reloads.
    class QuickAccess : private IStateSerializer
    {
        std::mutex m_Mutex;
        std::vector<std::string> m_Favorites, m_Recent;
        std::atomic<bool> m_Pending{false};

        static std::vector<std::string> ReadIds(const nlohmann::json& value, size_t limit)
        {
            std::vector<std::string> ids;
            if (!value.is_array()) return ids;
            for (const auto& id : value)
            {
                if (!id.is_string()) continue;
                const auto text = id.get<std::string>();
                if (text.empty() || text.size() > 1024 || std::ranges::find(ids, text) != ids.end()) continue;
                ids.push_back(text);
                if (ids.size() == limit) break;
            }
            return ids;
        }
        QuickAccess() : IStateSerializer("lx_quick_access") {}
        bool IsStateDirty() override { return m_Pending || IStateSerializer::IsStateDirty(); }
        void SaveStateImpl(nlohmann::json& state) override
        {
            std::lock_guard lock(m_Mutex);
            state = {{"favorites", m_Favorites}, {"recent", m_Recent}};
            m_Pending = false;
        }
        void LoadStateImpl(nlohmann::json& state) override
        {
            std::lock_guard lock(m_Mutex);
            m_Favorites = ReadIds(state.value("favorites", nlohmann::json{}), 500);
            m_Recent = ReadIds(state.value("recent", nlohmann::json{}), 20);
            m_Pending = false;
        }
    public:
        static QuickAccess& Get() { static QuickAccess instance; return instance; }
        void Record(const std::string& id)
        {
            if (id.empty()) return;
            std::lock_guard lock(m_Mutex);
            if (!m_Recent.empty() && m_Recent.front() == id) return;
            std::erase(m_Recent, id);
            m_Recent.insert(m_Recent.begin(), id);
            if (m_Recent.size() > 20) m_Recent.resize(20);
            m_Pending = true;
        }
        void ToggleFavorite(const std::string& id)
        {
            std::lock_guard lock(m_Mutex);
            if (std::ranges::find(m_Favorites, id) != m_Favorites.end()) std::erase(m_Favorites, id);
            else if (m_Favorites.size() < 500) m_Favorites.push_back(id);
            m_Pending = true;
        }
        std::vector<std::string> Favorites() { std::lock_guard lock(m_Mutex); return m_Favorites; }
        std::vector<std::string> Recent() { std::lock_guard lock(m_Mutex); return m_Recent; }
        void ClearRecent() { std::lock_guard lock(m_Mutex); m_Recent.clear(); m_Pending = true; }
    };
}
