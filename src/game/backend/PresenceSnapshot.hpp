#pragma once
#include "SavedPlayerData.hpp"
#include "types/socialclub/rlQueryPresenceAttributesContext.hpp"
#include <algorithm>
#include <span>
#include <string>

namespace YimMenu
{
    inline FetchedPlayerData DecodePresence(std::span<const rage::rlQueryPresenceAttributesContext> contexts)
    {
        FetchedPlayerData data;
        if (contexts.size() != 9) return data;
        using Type = rage::rlQueryPresenceAttributesContext::Type;
        constexpr const char* keys[] = {"gstype", "gsinfo", "sctv", "gshost", "trinfo", "trhost", "mp_mis_str", "mp_mis_id", "mp_curr_gamemode"};
        for (std::size_t i = 0; i < contexts.size(); ++i)
        {
            const bool text = i == 1 || i == 4 || i == 6 || i == 7;
            const auto& ctx = contexts[i];
            const auto end = std::find(std::begin(ctx.m_Key), std::end(ctx.m_Key), '\0');
            if (std::string_view(ctx.m_Key, end - std::begin(ctx.m_Key)) != keys[i]
                || ctx.m_Type != (text ? Type::STRING : Type::INT)) return data;
        }
        const auto text = [&](std::size_t index) {
            const auto& value = contexts[index].m_Value.m_StringValue;
            return std::string(value, std::find(std::begin(value), std::end(value), '\0'));
        };
        const auto state = contexts[0].m_Value.m_IntValue;
        if (text(1).empty() || state >= static_cast<std::uint64_t>(FetchedPlayerData::GameState::MAX)) return data;
        data.m_GameState = static_cast<FetchedPlayerData::GameState>(state);
        data.m_Spectating = contexts[2].m_Value.m_IntValue != 0;
        data.m_HostOfSession = contexts[3].m_Value.m_IntValue != 0;
        data.m_InTransition = !text(4).empty();
        data.m_HostOfTransition = contexts[5].m_Value.m_IntValue != 0;
        switch (const auto mission = contexts[8].m_Value.m_IntValue)
        {
        case 0: case 1: case 2: case 3: case 6: case 11: case 12: case 13:
            data.m_MissionType = static_cast<FetchedPlayerData::MissionType>(mission); break;
        default: break;
        }
        data.m_MissionId = text(7);
        const auto missionName = text(6);
        if (!missionName.empty()) data.m_MissionName = missionName;
        return data;
    }
}
