#pragma once
#include "core/util/Joaat.hpp"
#include <atomic>
#include <cstdint>
#include <functional>
#include <format>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

inline bool g_Running = true;
namespace YimMenu
{
    struct PlayerIdentity
    {
        std::uint64_t epoch = 1, generation = 1, rid = 123456789123ULL;
        std::uint8_t slot = 2;
        explicit operator bool() const { return generation != 0 && slot < 32; }
    };
    struct PlayerInfoSnapshot { PlayerIdentity identity; bool local = true; };
    using PlayerInfoList = std::vector<PlayerInfoSnapshot>;
    using PlayerInfoListSnapshot = std::shared_ptr<const PlayerInfoList>;
    namespace RankEditorTest
    {
        struct Write { joaat_t stat; int value; bool save; };
        inline bool active = true, started = true, transition = false, switching = false;
        inline bool playing = true, exists = true, isPed = true, dead = false, dying = false, modelIsPed = true;
        inline bool characterReadable = true, rankReadable = true, rpReadable = true, resolves = true, accepts = true;
        inline int freemode = 1, player = 2, ped = 42, character = 0, rank = 30, rp = 177100;
        inline joaat_t model = 123;
        inline PlayerInfoListSnapshot snapshot = std::make_shared<const PlayerInfoList>(PlayerInfoList{PlayerInfoSnapshot{}});
        inline std::vector<Write> writes;
        inline std::vector<std::function<void()>> jobs;
        inline std::function<void()> onCharacterRead;
        inline bool rejectQueue = false;
        inline std::string click;
        inline std::optional<int> rankInput;
        inline std::vector<bool> disabled;
        inline int characterReads = 0, sessionRank = 30, sessionRP = 177100, yields = 0;
        inline bool applyLiveOnYield = false;
        inline std::vector<std::string> logs;
        template<class... Args> void Log(std::format_string<Args...> format,Args&&... args)
        { logs.push_back(std::format(format,std::forward<Args>(args)...)); }
        inline void Reset()
        {
            active = started = playing = exists = isPed = modelIsPed = characterReadable = rankReadable = rpReadable = resolves = accepts = true;
            transition = switching = dead = dying = rejectQueue = false;
            freemode = 1; player = 2; ped = 42; character = 0; rank = 30; rp = 177100; model = 123;
            snapshot = std::make_shared<const PlayerInfoList>(PlayerInfoList{PlayerInfoSnapshot{}});
            writes.clear(); jobs.clear(); onCharacterRead = {}; click.clear(); rankInput = {}; disabled.clear(); characterReads = 0; sessionRank = 30; sessionRP = 177100; yields = 0; applyLiveOnYield = false;
            g_Running = true;
            logs.clear();
        }
        inline void Drain() { auto pending = std::exchange(jobs, {}); for (auto& job : pending) job(); }
        inline bool Disabled() { for (bool value : disabled) if (value) return true; return false; }
    }
    struct UIItem { std::string m_SearchLabel; virtual ~UIItem() = default; virtual void Draw() = 0; };
    struct Category
    {
        std::string name;
        std::vector<std::shared_ptr<UIItem>> items;
        explicit Category(std::string title) : name(std::move(title)) {}
        void AddItem(std::shared_ptr<UIItem> item) { items.push_back(std::move(item)); }
    };
    struct FiberPool
    {
        static void Push(std::function<void()> job)
        {
            if (RankEditorTest::rejectQueue) throw std::runtime_error("queue unavailable");
            RankEditorTest::jobs.push_back(std::move(job));
        }
    };
    struct ScriptMgr
    {
        static void Yield()
        {
            ++RankEditorTest::yields;
            if (RankEditorTest::applyLiveOnYield && !RankEditorTest::writes.empty())
            {
                RankEditorTest::rank = RankEditorTest::sessionRank = 120;
                RankEditorTest::rp = RankEditorTest::sessionRP = RankEditorTest::writes.back().value;
            }
        }
    };
    struct Players
    {
        struct Handle { int GetRank() const { return RankEditorTest::sessionRank; } int GetRP() const { return RankEditorTest::sessionRP; } void* GetHandle() const { return RankEditorTest::resolves ? reinterpret_cast<void*>(1) : nullptr; } };
        static auto GetInfoSnapshot() { return RankEditorTest::snapshot; }
        static Handle Resolve(const PlayerIdentity&) { return {}; }
    };
}
namespace NETWORK
{
    inline bool NETWORK_IS_SESSION_ACTIVE() { return YimMenu::RankEditorTest::active; }
    inline bool NETWORK_IS_SESSION_STARTED() { return YimMenu::RankEditorTest::started; }
    inline bool NETWORK_IS_IN_TRANSITION() { return YimMenu::RankEditorTest::transition; }
}
namespace STREAMING
{
    inline bool IS_PLAYER_SWITCH_IN_PROGRESS() { return YimMenu::RankEditorTest::switching; }
    inline bool IS_MODEL_A_PED(YimMenu::joaat_t) { return YimMenu::RankEditorTest::modelIsPed; }
}
namespace SCRIPT { inline int GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH(YimMenu::joaat_t) { return YimMenu::RankEditorTest::freemode; } }
namespace PLAYER
{
    inline int PLAYER_ID() { return YimMenu::RankEditorTest::player; }
    inline int PLAYER_PED_ID() { return YimMenu::RankEditorTest::ped; }
    inline bool IS_PLAYER_PLAYING(int) { return YimMenu::RankEditorTest::playing; }
}
namespace ENTITY
{
    inline bool DOES_ENTITY_EXIST(int) { return YimMenu::RankEditorTest::exists; }
    inline bool IS_ENTITY_A_PED(int) { return YimMenu::RankEditorTest::isPed; }
    inline bool IS_ENTITY_DEAD(int, bool) { return YimMenu::RankEditorTest::dead; }
    inline auto GET_ENTITY_MODEL(int) { return YimMenu::RankEditorTest::model; }
}
namespace PED { inline bool IS_PED_DEAD_OR_DYING(int, bool) { return YimMenu::RankEditorTest::dying; } }
namespace STATS
{
    inline bool STAT_GET_INT(YimMenu::joaat_t stat, int* value, int)
    {
        using namespace YimMenu::RankEditorTest;
        if (stat == "MPPLY_LAST_MP_CHAR"_J)
        {
            ++characterReads;
            if (auto callback = std::exchange(onCharacterRead, {})) callback();
            if (!characterReadable) return false;
            *value = character; return true;
        }
        if (stat == "MP0_CHAR_RANK_FM"_J || stat == "MP1_CHAR_RANK_FM"_J)
        { if (!rankReadable) return false; *value = rank; return true; }
        if (stat == "MP0_CHAR_XP_FM"_J || stat == "MP1_CHAR_XP_FM"_J)
        { if (!rpReadable) return false; *value = rp; return true; }
        throw std::runtime_error("unexpected stat read");
    }
    inline bool STAT_SET_INT(YimMenu::joaat_t stat, int value, bool save)
    {
        YimMenu::RankEditorTest::writes.push_back({stat, value, save});
        return YimMenu::RankEditorTest::accepts;
    }
}
namespace ImGui
{
    template<class... T> void TextWrapped(const char*, T...) {}
    template<class... T> void Text(const char*, T...) {}
    inline void TextUnformatted(const char*) {}
    inline void BeginDisabled(bool disabled = true) { YimMenu::RankEditorTest::disabled.push_back(disabled); }
    inline void EndDisabled() { YimMenu::RankEditorTest::disabled.pop_back(); }
    inline bool Button(const char* label)
    {
        using namespace YimMenu::RankEditorTest;
        if (Disabled() || click != label) return false;
        click.clear(); return true;
    }
    inline bool InputInt(const char*, int* value, int, int)
    {
        using namespace YimMenu::RankEditorTest;
        if (Disabled() || !rankInput) return false;
        *value = *std::exchange(rankInput, {}); return true;
    }
}
