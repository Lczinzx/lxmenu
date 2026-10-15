#include <cstdint>
#include <cstring>
#include <nlohmann/json.hpp>
#include "game/backend/PresenceSnapshot.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace YimMenu;
void Check(bool value,const char* text){if(!value)throw std::runtime_error(text);std::cout<<"PASS "<<text<<'\n';}
int main()
{
    using C=rage::rlQueryPresenceAttributesContext;using T=C::Type;
    const auto make=[] {
        return std::array{C("gstype",T::INT,5ull),C("gsinfo",T::STRING,"session"),C("sctv",T::INT,0ull),
            C("gshost",T::INT,1ull),C("trinfo",T::STRING,""),C("trhost",T::INT,0ull),
            C("mp_mis_str",T::STRING,"Mission label"),C("mp_mis_id",T::STRING,"mission-id"),C("mp_curr_gamemode",T::INT,2ull)};
    };
    const FetchedPlayerData empty;
    Check(empty.m_GameState==FetchedPlayerData::GameState::INVALID&&empty.m_MissionType==FetchedPlayerData::MissionType::NONE,
        "presence defaults are explicitly offline and no mission");
    Check(!empty.m_HostOfSession&&!empty.m_HostOfTransition&&!empty.m_Spectating&&!empty.m_InTransition,
        "all presence boolean fields are initialized");
    auto contexts=make();auto data=DecodePresence(contexts);
    Check(data.m_GameState==FetchedPlayerData::GameState::PUBLIC&&data.m_HostOfSession,"valid presence retains session state and host flag");
    Check(data.m_MissionId=="mission-id"&&data.m_MissionName=="Mission label","mission ID and display name use their distinct response fields");
    Check(!data.m_InTransition&&!data.m_HostOfTransition,"empty transition is deterministically false");
    contexts[4].m_Value=rage::rlPresenceAttributeValue("transition");contexts[5].m_Value.m_IntValue=1;
    data=DecodePresence(contexts);Check(data.m_InTransition&&data.m_HostOfTransition,"transition fields are read when present");
    Check(DecodePresence(std::span(contexts).first(8)).m_GameState==FetchedPlayerData::GameState::INVALID,"short presence array is refused");
    contexts=make();contexts[1].m_Type=T::INT;
    Check(DecodePresence(contexts).m_GameState==FetchedPlayerData::GameState::INVALID,"unexpected value type is refused before union interpretation");
    contexts=make();std::memset(contexts[0].m_Key,'x',sizeof(contexts[0].m_Key));
    Check(DecodePresence(contexts).m_GameState==FetchedPlayerData::GameState::INVALID,"unterminated or mismatched context key is bounded and refused");
    contexts=make();contexts[0].m_Value.m_IntValue=UINT64_MAX;
    Check(DecodePresence(contexts).m_GameState==FetchedPlayerData::GameState::INVALID,"invalid negative session code is treated as offline");
    contexts=make();contexts[0].m_Value.m_IntValue=6;
    Check(DecodePresence(contexts).m_GameState==FetchedPlayerData::GameState::INVALID,"out-of-range session code is refused");
    contexts=make();contexts[1].m_Value=rage::rlPresenceAttributeValue("");
    Check(DecodePresence(contexts).m_GameState==FetchedPlayerData::GameState::INVALID,"empty session descriptor is offline");
    contexts=make();std::memset(contexts[6].m_Value.m_StringValue,'n',256);std::memset(contexts[7].m_Value.m_StringValue,'i',256);
    data=DecodePresence(contexts);Check(data.m_MissionId.size()==256&&data.m_MissionName->size()==256,"nonterminated response strings never read beyond their 256-byte fields");
    contexts=make();contexts[8].m_Value.m_IntValue=999;
    Check(DecodePresence(contexts).m_MissionType==FetchedPlayerData::MissionType::NONE,"unknown mission code does not create an invalid enum");
    contexts=make();contexts[6].m_Value=rage::rlPresenceAttributeValue("");
    Check(!DecodePresence(contexts).m_MissionName,"missing mission name remains absent");
}
