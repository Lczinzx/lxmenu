#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <format>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>
#include "core/util/Joaat.hpp"
#include "types/script/scrVector.hpp"
using namespace std::chrono_literals;
struct ImVec4 { ImVec4(float,float,float,float){} };
enum { ImGuiCol_Text };
namespace rage {
    struct scrThread {
        enum class State {RUNNING,KILLED};
        struct {std::uint32_t m_ThreadId=1,m_StackSize=8192;State m_State=State::RUNNING;} m_Context;
        void* m_Stack{};
    };
}
struct CNetGamePlayer { const char* GetName(){return "test host";} };
struct CGameScriptHandlerNetComponent {
    bool local=true; CNetGamePlayer host;
    bool IsLocalPlayerHost(){return local;} CNetGamePlayer* GetHost(){return &host;}
};
struct GtaThread : rage::scrThread {CGameScriptHandlerNetComponent* m_NetComponent{};};
enum class eRandomEventClientInitState {INITIALIZING,INITIALIZED};
enum class eRandomEventInitState {INITIALIZING,INITIALIZED};
enum class eRandomEventClientState {INACTIVE,ACTIVE};
enum class eRandomEventState {INACTIVE,AVAILABLE,ACTIVE,CLEANUP};
using TestPosition=rage::scrVector;
struct GPBD_FM_2 {
    struct Entry {struct {eRandomEventClientInitState InitState=eRandomEventClientInitState::INITIALIZED;struct {eRandomEventClientState State=eRandomEventClientState::INACTIVE;} EventData[24];} RandomEventsClientData;} Entries[32];
    static GPBD_FM_2* Get();
};
struct GSBD_RandomEvents {
    eRandomEventInitState InitState=eRandomEventInitState::INITIALIZED;
    struct Event {eRandomEventState State=eRandomEventState::INACTIVE;int Subvariation{};float TriggerRange{};TestPosition TriggerPosition;struct {int Time{},IsInitialized=1;} TimerState;} EventData[24];
    static GSBD_RandomEvents* Get();
};
struct RANDOM_EVENTS_FREEMODE_DATA {
    struct {int InactiveTime=1800000,AvailableTime=900000;} EventData[24];
    struct {struct {int FMMCType{};} FMMCData[24];} MissionData;
    static RANDOM_EVENTS_FREEMODE_DATA* Get(rage::scrThread*);
};
namespace YimMenu {
    inline bool g_Running=true;
    struct PlayerIdentity {std::uint64_t epoch=0,generation=0,rid=0;std::uint8_t slot=255;bool operator==(const PlayerIdentity&)const=default;explicit operator bool()const{return generation&&slot<32;}};
    struct PlayerInfoSnapshot {bool local=true;PlayerIdentity identity{1,1,1,0};};
    struct Player {int GetId()const;};
    struct Ped {explicit operator bool()const;void TeleportTo(const rage::fvector3&);};
    namespace RandomTest {
        inline bool online=true,transitioning=false,switching=false,hasPed=true;
        inline std::uint32_t time=1000;
        inline int slot=0,queries=0,variations=3,starts=0,stops=0,hostCalls=0,teleports=0,contextReads=0;
        inline std::vector<int> startedTypes,stoppedTypes;
        inline std::vector<std::function<void()>> jobs;
        inline std::vector<std::function<void()>> renders;
        inline std::vector<std::string> errors;
        inline std::function<void()> onQuery,onYield;
        inline std::string click,checkbox;
        inline bool checkboxValue=false;
        inline int selected=-1,inputValue=0;
        inline std::string inputLabel;
        inline std::vector<bool> disabled;
        inline GPBD_FM_2 clients;
        inline GSBD_RandomEvents server;
        inline RANDOM_EVENTS_FREEMODE_DATA locals;
        inline GPBD_FM_2* clientsPtr=&clients;
        inline GSBD_RandomEvents* serverPtr=&server;
        inline RANDOM_EVENTS_FREEMODE_DATA* localsPtr=&locals;
        inline GtaThread freemode,eventThread;
        inline CGameScriptHandlerNetComponent net;
        inline rage::scrThread* freemodePtr=&freemode;
        inline rage::scrThread* eventPtr=&eventThread;
        inline auto players=std::make_shared<std::vector<PlayerInfoSnapshot>>(1);
        inline void Drain(){auto pending=std::exchange(jobs,{});for(auto& job:pending)job();}
    }
    inline int Player::GetId()const{return RandomTest::slot;}
    inline Ped::operator bool()const{return RandomTest::hasPed;}
    inline void Ped::TeleportTo(const rage::fvector3&){++RandomTest::teleports;}
    struct Self {static Player GetPlayer(){return{};}static Ped GetPed(){return{};}};
    struct Players {static auto GetInfoSnapshot(){return RandomTest::players;}};
    inline struct {bool* IsSessionStarted=&RandomTest::online;std::uint32_t* NetworkTime=&RandomTest::time;} Pointers;
    namespace NETWORK {inline bool NETWORK_IS_IN_TRANSITION(){++RandomTest::contextReads;return RandomTest::transitioning;}}
    namespace STREAMING {inline bool IS_PLAYER_SWITCH_IN_PROGRESS(){return RandomTest::switching;}}
    struct ScriptPointer {ScriptPointer(const char*,const char*){}ScriptPointer Add(int){return *this;}ScriptPointer Rip(){return *this;}};
    struct ScriptFunction {
        std::uint32_t hash{};std::string name;
        ScriptFunction(std::uint32_t h,ScriptPointer p):hash(h){}
        template<class T,class...Args>T Call(Args...){
            if constexpr(std::is_void_v<T>){++RandomTest::stops;RandomTest::stoppedTypes.push_back(hash);}
            else {++RandomTest::queries;if(RandomTest::onQuery)RandomTest::onQuery();return static_cast<T>(RandomTest::variations);}
        }
    };
    namespace Scripts {
        inline rage::scrThread* FindScriptThread(std::uint32_t hash){return hash=="freemode"_J?RandomTest::freemodePtr:RandomTest::eventPtr;}
        inline void ForceScriptHost(rage::scrThread*){++RandomTest::hostCalls;}
    }
    struct SCRIPT_EVENT_REQUEST_RANDOM_EVENT {int FMMCType{},Subvariation{},PlayersToSend{};void Send(){++RandomTest::starts;RandomTest::startedTypes.push_back(FMMCType);}};
    struct ScriptMgr {static void Yield(std::chrono::milliseconds){if(RandomTest::onYield)RandomTest::onYield();}};
    struct FiberPool {static void Push(std::function<void()> job){RandomTest::jobs.push_back(std::move(job));}};
    struct Tunable {Tunable(std::uint32_t){}bool IsReady(){return true;}template<class T>T Get(){return 5;}};
    struct ScriptGlobal {mutable int value{};ScriptGlobal(int){}ScriptGlobal At(int){return *this;}bool CanAccess()const{return false;}template<class T>T As()const{return reinterpret_cast<T>(&value);}};
    struct Tunables {static std::optional<ScriptGlobal> GetTunable(std::uint32_t){return std::nullopt;}};
    struct Patch {bool enabled{};int enables{},disables{};void Enable(){enabled=true;++enables;}void Disable(){enabled=false;++disables;}};
    using ScriptPatch=std::shared_ptr<Patch>;
    struct ScriptPatches {inline static std::vector<std::pair<std::uint32_t,ScriptPatch>> created;static ScriptPatch AddPatch(std::uint32_t hash,ScriptPointer,std::vector<std::uint8_t>){auto patch=std::make_shared<Patch>();created.push_back({hash,patch});return patch;}};
    enum class NotificationType {Error};
    struct Notifications {static void Show(const char*,const std::string& text,NotificationType){RandomTest::errors.push_back(text);}};
    struct UIItem {virtual ~UIItem()=default;};
    struct Category:UIItem {Category(const char*){}void AddItem(std::shared_ptr<UIItem>){} };
    struct ImGuiItem:UIItem {ImGuiItem(std::function<void()> render){RandomTest::renders.push_back(std::move(render));}};
}
inline GPBD_FM_2* GPBD_FM_2::Get(){return YimMenu::RandomTest::clientsPtr;}
inline GSBD_RandomEvents* GSBD_RandomEvents::Get(){return YimMenu::RandomTest::serverPtr;}
inline RANDOM_EVENTS_FREEMODE_DATA* RANDOM_EVENTS_FREEMODE_DATA::Get(rage::scrThread*){return YimMenu::RandomTest::localsPtr;}
namespace ImGui {
    template<class...Args>void TextWrapped(const char*,Args...){}template<class...Args>void Text(const char*,Args...){}
    template<class...Args>void TextColored(ImVec4,const char*,Args...){}template<class...Args>void SetTooltip(const char*,Args...){}
    inline bool BeginCombo(const char*,const char*){return YimMenu::RandomTest::selected>=0;}inline void EndCombo(){}
    inline void PushStyleColor(int,ImVec4){}inline void PopStyleColor(){}
    inline bool Selectable(const char*,bool){static int index=0;const int current=index;index=(index+1)%24;if(current==YimMenu::RandomTest::selected){YimMenu::RandomTest::selected=-2;return true;}return false;}
    inline bool InputInt(const char* label,int* value){if(YimMenu::RandomTest::inputLabel!=label)return false;*value=YimMenu::RandomTest::inputValue;YimMenu::RandomTest::inputLabel.clear();return true;}
    inline void BeginDisabled(bool disabled=true){YimMenu::RandomTest::disabled.push_back(disabled);}inline void EndDisabled(){YimMenu::RandomTest::disabled.pop_back();}
    inline bool Enabled(){return std::ranges::none_of(YimMenu::RandomTest::disabled,[](bool d){return d;});}
    inline bool Button(const char* label){if(!Enabled()||YimMenu::RandomTest::click!=label)return false;YimMenu::RandomTest::click.clear();return true;}
    inline bool SmallButton(const char* label){return Button(label);}inline bool IsItemHovered(){return false;}
    inline void SameLine(){}inline void SeparatorText(const char*){}
    inline bool Checkbox(const char* label,bool* value){if(!Enabled()||YimMenu::RandomTest::checkbox!=label)return false;*value=YimMenu::RandomTest::checkboxValue;YimMenu::RandomTest::checkbox.clear();return true;}
}
