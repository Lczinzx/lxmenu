#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <iostream>
#include <ranges>

#define LOGF(...) ((void)0)
#define LOG(...) std::cerr
constexpr std::uint32_t operator""_J(const char* text, std::size_t size)
{
    std::uint32_t value = 2166136261u;
    for (std::size_t i = 0; i < size; ++i) value = (value ^ static_cast<unsigned char>(text[i])) * 16777619u;
    return value;
}

struct CNetGamePlayer { std::uint8_t m_PlayerIndex = 0; std::uint32_t m_MessageId = 0; };
namespace rage
{
    struct netEventMgr {};
    struct datBitBuffer { template<class T> T Read(unsigned) { return T{}; } };
    struct netGameEvent
    {
        enum class Type : std::uint16_t
        {
            REQUEST_CONTROL_EVENT, WEAPON_DAMAGE_EVENT, EXPLOSION_EVENT, CHANGE_RADIO_STATION_EVENT,
            DOOR_BREAK_EVENT, SCRIPTED_GAME_EVENT, SCRIPT_WORLD_STATE_EVENT, SCRIPT_ENTITY_STATE_CHANGE_EVENT,
            NETWORK_PLAY_SOUND_EVENT, REPORT_MYSELF_EVENT, ACTIVATE_VEHICLE_SPECIAL_ABILITY_EVENT, RAGDOLL_REQUEST_EVENT
        };
    };
}
struct TestPosition { float GetDistance(TestPosition) const { return 1000.0f; } };
struct CGameScriptId { std::uint32_t m_Hash = 0; void Deserialize(rage::datBitBuffer&) {} };
struct CExplosionEvent
{
    std::int16_t m_InteriorIndex = 0; bool m_IsInvisible = false; TestPosition m_Position{};
    float m_CameraShake = 0, m_DamageScale = 0;
    void Deserialize(rage::datBitBuffer&) {}
};
struct CPlaySoundEvent
{
    std::uint32_t m_RefHash = 0, m_SoundHash = 0; bool m_IsEntity = false;
    CGameScriptId m_ScriptId{}; int m_SoundId = 0;
    void Deserialize(rage::datBitBuffer&) {}
};
struct CWeaponDamageEvent { std::uint32_t m_WeaponType = 0; void Deserialize(rage::datBitBuffer&) {} };
struct CScriptedGameEvent { bool Deserialize(rage::datBitBuffer&) { return true; } };
struct CScriptWorldStateEvent { enum class Type { PopGroupOverride, PopMultiplierArea }; };
struct CScriptEntityStateChangeEvent
{
    enum class Type { SettingOfTaskVehicleTempAction, SetVehicleLockState, SetPedFacialIdleAnimOverride, SetVehicleExclusiveDriver };
};
struct CUpdateFxnEvent { int m_0x30 = 0; void Deserialize(rage::datBitBuffer&) {} };
struct CActivateVehicleSpecialAbilityEvent { int m_VehicleId = 99; void Deserialize(rage::datBitBuffer&) {} };
struct CRagdollRequestEvent { int m_PedToRagdoll = 99; void Deserialize(rage::datBitBuffer&) {} };
enum class eOrbitalBitset { kOrbitalCannonActive };
struct TestOrbitalBits { bool IsSet(eOrbitalBitset) const { return true; } };
struct GlobalPlayerBD
{
    struct Entry { TestOrbitalBits OrbitalBitset; };
    std::array<Entry, 32> Entries{};
    static GlobalPlayerBD* Get() { static GlobalPlayerBD value; return &value; }
};
namespace NETWORK { inline bool NETWORK_IS_ACTIVITY_SESSION() { return false; } }
namespace YimMenu
{
    struct Vehicle
    {
        explicit operator bool() const { return false; }
        int GetNetworkObjectId() const { return 0; }
        bool IsRemote() const { return false; }
    };
    struct Ped
    {
        int GetNetworkObjectId() const { return 0; }
        int GetVehicleObjectId() const { return 0; }
        Vehicle GetVehicle() const { return {}; }
        TestPosition GetPosition() const { return {}; }
    };
    struct Player
    {
        CNetGamePlayer* handle{};
        CNetGamePlayer* GetHandle() const { return handle; }
        int GetId() const { return handle ? handle->m_PlayerIndex : -1; }
        const char* GetName() const { return "test"; }
        Ped GetPed() const { return {}; }
    };
    namespace EventAckTest
    {
        inline CNetGamePlayer target{0, 22};
        inline CNetGamePlayer* targetHandle = &target;
        inline std::function<bool()> filter = [] { return false; };
    }
    struct Self
    {
        static Player GetPlayer() { return Player{EventAckTest::targetHandle}; }
        static Ped GetPed() { return {}; }
        static Vehicle GetVehicle() { return {}; }
    };
    struct LoopedCommand { bool GetState() const { return false; } };
    struct Commands { template<class T> static T* GetCommand(std::uint32_t) { static T value; return &value; } };
    struct TestPointers
    {
        std::function<bool(std::uintptr_t, CNetGamePlayer*, std::uint32_t, std::uint32_t)> EventAck;
        std::function<void(rage::netEventMgr*, CNetGamePlayer*)> SendEventAck;
        rage::netEventMgr** NetEventMgr{};
    };
    inline TestPointers Pointers;
    namespace Hooks::Network
    {
        void ReceiveNetGameEvent(Player, std::uint16_t, std::uint32_t, std::uint32_t, rage::datBitBuffer&);
        inline bool HandleScriptedGameEvent(Player, CScriptedGameEvent&) { return EventAckTest::filter(); }
    }
}
