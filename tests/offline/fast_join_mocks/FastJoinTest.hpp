#pragma once
#include "core/util/Joaat.hpp"
#include <string>
#include <utility>
#define TRUE 1
namespace rage { struct scrNativeCallContext { int result{}; void SetReturnValue(int value){result=value;} }; }
enum class NativeIndex { NETWORK_HAS_RECEIVED_HOST_BROADCAST_DATA };
enum class eFreemodeState { INVALID, RUNNING };
struct GSBD
{
    eFreemodeState FreemodeState=eFreemodeState::INVALID;
    int CayoPericoStrandedAnimalChoice{};
    static GSBD* Get();
};
namespace YimMenu::FastJoinTest
{
    inline bool activity{},transition{},toGame{},host{},switching=true,originalResult{};
    inline int originalCalls{},hooks{},reads{};
    inline joaat_t script="freemode"_J;
    inline GSBD state;
    inline GSBD* available=&state;
}
inline GSBD* GSBD::Get(){++YimMenu::FastJoinTest::reads;return YimMenu::FastJoinTest::available;}
namespace YimMenu
{
    class BoolCommand
    {
        bool m_State{};
    protected:
        virtual void OnEnable(){}
    public:
        BoolCommand(std::string,std::string,std::string){}
        bool GetState(){return m_State;}
        void SetState(bool enabled){m_State=enabled;if(enabled)OnEnable();}
    };
    struct NativeHooks { static void AddHook(joaat_t,NativeIndex,void(*)(rage::scrNativeCallContext*)){++FastJoinTest::hooks;} };
    namespace NETWORK
    {
        inline bool NETWORK_IS_ACTIVITY_SESSION(){return FastJoinTest::activity;}
        inline bool NETWORK_IS_IN_TRANSITION(){return FastJoinTest::transition;}
        inline bool NETWORK_IS_TRANSITION_TO_GAME(){return FastJoinTest::toGame;}
        inline bool NETWORK_IS_HOST_OF_THIS_SCRIPT(){return FastJoinTest::host;}
        inline bool NETWORK_HAS_RECEIVED_HOST_BROADCAST_DATA(){++FastJoinTest::originalCalls;return FastJoinTest::originalResult;}
    }
    namespace STREAMING { inline bool IS_PLAYER_SWITCH_IN_PROGRESS(){return FastJoinTest::switching;} }
    namespace SCRIPT { inline joaat_t GET_HASH_OF_THIS_SCRIPT_NAME(){return FastJoinTest::script;} }
}
