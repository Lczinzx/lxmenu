#pragma once
#include <cstdint>
#include <format>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include "types/network/rlGamerInfo.hpp"

namespace DiagnosticTest
{
    inline bool active=false, started=false, transition=false, overlay=false, hosting=false;
    inline bool signedIn=true, signedOnline=true, cloud=true, credentials=true, strict=false;
    inline bool hostConnected=true, relay=false, playerValid=true, infoAvailable=true;
    inline bool commandsAvailable=true;
    inline int players=0, host=-1, local=5, relayCalls=0, infoCalls=0, reads=0;
    inline rage::rlGamerInfo gamerInfo{};
    inline std::vector<std::string> logs;
    template<class... Args> void Log(std::format_string<Args...> format, Args&&... args)
    { logs.push_back(std::format(format,std::forward<Args>(args)...)); }
}
#define LOGF(level, ...) DiagnosticTest::Log(__VA_ARGS__)
constexpr std::uint32_t operator""_J(const char* text, std::size_t length)
{ std::uint32_t hash=0;for(std::size_t i=0;i<length;++i)hash=hash*33+text[i];return hash; }
namespace YimMenu
{
    class BoolCommand
    {
    public:
        bool state=false, ready=true;
        bool GetState() const { return state; }
        bool IsReady() const { return ready; }
    };
    class LoopedCommand
    {
    protected:
        bool m_State=false;
        virtual void OnEnable() {}
        virtual void OnTick()=0;
    public:
        LoopedCommand(std::string,std::string,std::string) {}
        void Restart() { OnEnable(); }
        void Tick() { OnTick(); }
    };
    namespace Commands
    {
        inline BoolCommand pool,fast;
        template<class T> T* GetCommand(std::uint32_t key)
        { if(!DiagnosticTest::commandsAvailable)return nullptr;return key=="cheaterpool"_J?&pool:&fast; }
    }
    struct DiagnosticPlayer
    {
        bool IsValid() const { return DiagnosticTest::playerValid; }
        rage::rlGamerInfo* GetGamerInfo()
        { ++DiagnosticTest::infoCalls;return DiagnosticTest::infoAvailable?&DiagnosticTest::gamerInfo:nullptr; }
    };
    struct Self { static DiagnosticPlayer GetPlayer() { return {}; } };
}
namespace NETWORK
{
    inline bool NETWORK_IS_SESSION_ACTIVE() { ++DiagnosticTest::reads;return DiagnosticTest::active; }
    inline bool NETWORK_IS_SESSION_STARTED() { return DiagnosticTest::started; }
    inline bool NETWORK_IS_IN_TRANSITION() { return DiagnosticTest::transition; }
    inline bool NETWORK_IS_SIGNED_IN() { return DiagnosticTest::signedIn; }
    inline bool NETWORK_IS_SIGNED_ONLINE() { return DiagnosticTest::signedOnline; }
    inline bool NETWORK_IS_CLOUD_AVAILABLE() { return DiagnosticTest::cloud; }
    inline bool NETWORK_HAS_VALID_ROS_CREDENTIALS() { return DiagnosticTest::credentials; }
    inline bool NETWORK_SHOULD_SHOW_STRICT_NAT_WARNING() { return DiagnosticTest::strict; }
    inline bool NETWORK_IS_HOST() { return DiagnosticTest::hosting; }
    inline int NETWORK_GET_NUM_CONNECTED_PLAYERS() { return DiagnosticTest::players; }
    inline int NETWORK_GET_HOST_PLAYER_INDEX() { return DiagnosticTest::host; }
    inline bool NETWORK_IS_PLAYER_CONNECTED(int) { return DiagnosticTest::hostConnected; }
    inline bool NETWORK_IS_CONNECTED_VIA_RELAY(int) { ++DiagnosticTest::relayCalls;return DiagnosticTest::relay; }
}
namespace HUD { inline bool IS_SOCIAL_CLUB_ACTIVE() { return DiagnosticTest::overlay; } }
namespace PLAYER { inline int PLAYER_ID() { return DiagnosticTest::local; } }
