#pragma once
#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace YimMenu
{
    inline constexpr std::array<std::string_view, 7> CharacterSkillStats = {
        "SCRIPT_INCREASE_STAM", "SCRIPT_INCREASE_STRN", "SCRIPT_INCREASE_LUNG",
        "SCRIPT_INCREASE_DRIV", "SCRIPT_INCREASE_FLY", "SCRIPT_INCREASE_SHO", "SCRIPT_INCREASE_STL"};

    struct SkillUpdateResult { int attempted = 0; int accepted = 0; };

    template<typename Write>
    std::optional<SkillUpdateResult> MaximizeCharacterSkills(int character, int selectedSkill, Write write)
    {
        if ((character != 0 && character != 1) || selectedSkill < -1 || selectedSkill >= static_cast<int>(CharacterSkillStats.size()))
            return std::nullopt;
        SkillUpdateResult result;
        for (int index = 0; index < static_cast<int>(CharacterSkillStats.size()); ++index)
        {
            if (selectedSkill != -1 && selectedSkill != index) continue;
            const auto stat = "MP" + std::to_string(character) + "_" + std::string(CharacterSkillStats[index]);
            ++result.attempted;
            if (write(stat, 100)) ++result.accepted;
        }
        return result;
    }
}
