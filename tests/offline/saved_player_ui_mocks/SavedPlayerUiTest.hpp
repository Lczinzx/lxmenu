#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <nlohmann/json.hpp>
#include "game/backend/SavedPlayerData.hpp"
#include "game/backend/SavedPlayerStore.hpp"
#include "game/gta/Network.hpp"
#include "core/util/Joaat.hpp"
struct ImVec2 { float x{},y{}; ImVec2(float a=0,float b=0):x(a),y(b){} };
struct ImColor {};
enum { ImGuiWindowFlags_NoBackground=0, ImGuiDataType_U64=0 };
namespace YimMenu::SavedUiTest
{
    inline std::vector<std::function<void()>> jobs;
    inline SavedPlayerStore::Records players;
    inline std::vector<std::uint64_t> joins;
    inline std::uint64_t oldId{},newId{},addedId{};
    inline std::string addedName,resolvedName,click;
    inline std::optional<std::string> input;
    inline std::optional<std::uint64_t> scalar;
    inline bool select{};
    inline std::function<void()> onResolve;
    inline void Drain() { auto pending=std::exchange(jobs,{}); for(auto& job:pending)job(); }
}
namespace ImGui
{
    namespace Colors { inline ImColor Gray,Red,Green,Yellow; }
    struct DrawList { void AddCircleFilled(ImVec2,float,ImColor){} };
    inline DrawList* GetWindowDrawList(){static DrawList value;return &value;}
    inline ImVec2 GetCursorScreenPos(){return{};} inline ImVec2 GetCursorPos(){return{};}
    inline void SetCursorPos(ImVec2){} inline void SetNextItemWidth(float){}
    inline void PushID(const char*){} inline void PopID(){} inline void SameLine(){}
    inline bool Selectable(const char*,bool){return std::exchange(YimMenu::SavedUiTest::select,false);}
    inline bool IsItemHovered(){return false;}
    template<class...T>void SetTooltip(const char*,T...){} template<class...T>void Text(const char*,T...){}
    inline void TextDisabled(const char*){} inline bool BeginListBox(const char*,ImVec2){return true;}inline void EndListBox(){}
    inline bool InputTextWithHint(const char*,const char*,char*,std::size_t){return false;}
    inline bool BeginChild(const char*,ImVec2,int,int){return true;}inline void EndChild(){}
    inline bool Checkbox(const char*,bool*){return false;}
    inline bool InputText(const char*,char* target,std::size_t size)
    {
        if(!YimMenu::SavedUiTest::input)return false;
        const auto value=std::exchange(YimMenu::SavedUiTest::input,{});
        std::strncpy(target,value->c_str(),size-1);target[size-1]='\0';return true;
    }
    inline bool InputScalar(const char*,int,void* target)
    {
        if(!YimMenu::SavedUiTest::scalar)return false;
        *static_cast<std::uint64_t*>(target)=*std::exchange(YimMenu::SavedUiTest::scalar,{});return true;
    }
    inline bool Button(const char* label)
    {
        if(YimMenu::SavedUiTest::click!=label)return false;
        YimMenu::SavedUiTest::click.clear();return true;
    }
}
namespace YimMenu
{
    struct UIItem {virtual ~UIItem()=default;};
    struct Category:UIItem {Category(std::string,int=0){} void AddItem(std::shared_ptr<UIItem>){} };
    using Group=Category;
    struct ImGuiItem:UIItem {ImGuiItem(std::function<void()>){} };
    struct BoolCommandItem:UIItem {BoolCommandItem(joaat_t,std::optional<std::string> = {}){} };
    struct CommandItem:UIItem {CommandItem(joaat_t,std::optional<std::string> = {}){} };
    struct ConditionalItem:UIItem {ConditionalItem(joaat_t,std::shared_ptr<UIItem>,bool=false){} };
    struct FiberPool {static void Push(std::function<void()> job){SavedUiTest::jobs.push_back(std::move(job));}};
    enum class NotificationType {Error};
    struct Notifications {static void Show(const char*,const char*,NotificationType){} };
    struct SavedPlayers
    {
        static auto GetSavedPlayers(){return SavedUiTest::players;}
        static std::optional<SavedPlayerStore::Record> GetPlayerData(std::uint64_t id)
        { if(auto it=SavedUiTest::players.find(id);it!=SavedUiTest::players.end())return it->second;return{}; }
        static bool EditPlayer(std::uint64_t id,std::uint64_t generation,const std::optional<std::string>& name,std::optional<bool> track)
        {
            auto it=SavedUiTest::players.find(id);if(it==SavedUiTest::players.end()||it->second.generation!=generation)return false;
            if(name)it->second.m_Name=*name;if(track)it->second.m_TrackPlayer=*track;return true;
        }
        static bool UpdateRockstarId(std::uint64_t oldId,std::uint64_t newId,std::uint64_t generation)
        {
            SavedUiTest::oldId=oldId;SavedUiTest::newId=newId;
            if(!newId||SavedUiTest::players.contains(newId))return false;
            SavedUiTest::players[newId]=SavedUiTest::players.at(oldId);
            SavedUiTest::players[newId].generation=generation+1;
            SavedUiTest::players.erase(oldId);return true;
        }
        static bool RemovePlayerData(std::uint64_t id,std::uint64_t){return SavedUiTest::players.erase(id)!=0;}
        static void AddPlayerData(std::uint64_t id,std::string_view name){SavedUiTest::addedId=id;SavedUiTest::addedName=name;}
        static void Save(){}
    };
    inline std::string_view FetchedPlayerData::GameStateToString(GameState){return "test";}
    inline std::string_view FetchedPlayerData::MissionTypeToString(MissionType){return "test";}
    namespace Network
    {
        inline void JoinRockstarId(std::uint64_t id){SavedUiTest::joins.push_back(id);}
        inline std::optional<std::uint64_t> ResolveRockstarId(std::string_view name)
        {
            SavedUiTest::resolvedName=name;
            if(auto callback=std::exchange(SavedUiTest::onResolve,{}))callback();
            return 987654321;
        }
    }
}
