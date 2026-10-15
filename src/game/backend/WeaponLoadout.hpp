#pragma once
#include "WeaponWorkshopCatalog.hpp"
#include "game/gta/data/Weapons.hpp"
#include "core/settings/JsonArchive.hpp"
#include <algorithm>
#include <limits>
#include <set>
#include <vector>

namespace YimMenu::WeaponLoadout
{
    struct PedIdentity
    {
        int handle = 0;
        joaat_t model = 0;
        bool Matches(int currentHandle, joaat_t currentModel) const
        {
            return handle != 0 && model != 0 && handle == currentHandle && model == currentModel;
        }
    };
    struct Weapon
    {
        joaat_t hash = 0;
        int ammo = 0;
        int clip = 0;
        int tint = 0;
        std::vector<joaat_t> components;
        struct CamoTint
        {
            joaat_t component = 0;
            int color = 0;
            bool operator==(const CamoTint&) const = default;
        };
        // Empty also represents a v1 file: retain the game's existing/default
        // camo colors rather than inventing an override for older arsenals.
        std::vector<CamoTint> camoTints;
        bool operator==(const Weapon&) const = default;
    };
    struct Loadout
    {
        std::string name;
        joaat_t selected = "WEAPON_UNARMED"_J;
        std::vector<Weapon> weapons;
        bool operator==(const Loadout&) const = default;
    };
    inline bool KnownWeapon(joaat_t hash)
    {
        return hash != "WEAPON_UNARMED"_J && std::ranges::find(g_WeaponHashes, hash) != g_WeaponHashes.end();
    }
    // NativeDB documents 32 component/livery colors (0..31). This is a
    // separate palette from GET_WEAPON_TINT_COUNT's primary weapon paints.
    // https://github.com/alloc8or/gta5-nativedb-data/blob/master/natives.json
    inline constexpr auto CamoColorNames = std::to_array<const char*>({
        "Cinza", "Cinza escuro", "Preto", "Branco", "Azul", "Ciano", "Verde-água", "Azul frio",
        "Azul escuro", "Azul real", "Ameixa", "Roxo escuro", "Roxo", "Vermelho", "Vinho", "Magenta",
        "Rosa", "Salmão", "Rosa choque", "Laranja ferrugem", "Marrom", "Terra", "Laranja", "Laranja claro",
        "Amarelo escuro", "Amarelo", "Marrom claro", "Verde-lima", "Oliva", "Musgo", "Turquesa", "Verde escuro"
    });
    inline bool ValidCamoColor(int color) { return color >= 0 && color < static_cast<int>(CamoColorNames.size()); }
    inline bool KnownMk2Camo(joaat_t weapon, joaat_t component)
    {
        if (!KnownWeapon(weapon)) return false;
        const auto identifier = ComponentIdentifier(component);
        const auto camo = identifier.find("_CAMO");
        if (!identifier.starts_with("COMPONENT_") || camo == identifier.npos || camo < 10) return false;
        const auto stem = identifier.substr(10, camo - 10);
        return stem.ends_with("_MK2") && Joaat("WEAPON_" + std::string(stem)) == weapon;
    }
    template<typename Read>
    int SnapshotCamoTint(joaat_t weapon, joaat_t component, bool installed, Read read)
    {
        if (!installed || !KnownMk2Camo(weapon, component)) return -1;
        const int color = read();
        return ValidCamoColor(color) ? color : -1;
    }
    template<typename Read>
    std::vector<Weapon::CamoTint> CaptureCamoTints(joaat_t weapon, const std::vector<joaat_t>& installedComponents, Read read)
    {
        std::vector<Weapon::CamoTint> result;
        for (const auto component : installedComponents)
        {
            const int color = SnapshotCamoTint(weapon, component, true, [&] { return read(component); });
            // GET_PED_WEAPON_COMPONENT_TINT_INDEX reports -1 for an invalid or
            // detached component. Never clamp that sentinel into a real color.
            if (ValidCamoColor(color)) result.push_back({component, color});
        }
        return result;
    }
    enum class CamoTintResult { Applied, Invalid, Unavailable, Refused };
    template<typename Available, typename Read, typename Write>
    CamoTintResult ApplyCamoTint(joaat_t weapon, joaat_t component, int color, Available available, Read read, Write write)
    {
        if (!KnownMk2Camo(weapon, component) || !ValidCamoColor(color)) return CamoTintResult::Invalid;
        if (!available() || !ValidCamoColor(read()) || !available()) return CamoTintResult::Unavailable;
        write(color);
        return read() == color ? CamoTintResult::Applied : CamoTintResult::Refused;
    }
    inline std::string FileKey(const std::string& name)
    {
        const auto key = JsonArchive::ProfileKey(name);
        for (const unsigned char c : name)
            if (c < 32 || c == 127) throw std::invalid_argument("O nome do arsenal contém caracteres de controle");
        return key;
    }
    inline std::uint64_t ReadUnsigned(const nlohmann::json& value, std::uint64_t maximum)
    {
        if (!value.is_number_integer() || (value.is_number_integer() && !value.is_number_unsigned() && value.get<std::int64_t>() < 0))
            throw std::invalid_argument("Valor inteiro inválido no arsenal");
        const auto number = value.get<std::uint64_t>();
        if (number > maximum) throw std::invalid_argument("Valor fora do limite no arsenal");
        return number;
    }
    inline void RequireFields(const nlohmann::json& object, std::initializer_list<std::string_view> fields)
    {
        if (!object.is_object() || object.size() != fields.size()) throw std::invalid_argument("Estrutura de arsenal inválida");
        for (const auto field : fields)
            if (!object.contains(field)) throw std::invalid_argument("Campo ausente no arsenal");
    }
    // Build the complete plan before invoking any game mutations.
    inline Loadout Parse(const nlohmann::json& root)
    {
        RequireFields(root, {"version", "name", "selected", "weapons"});
        const auto version = ReadUnsigned(root.at("version"), 2);
        if ((version != 1 && version != 2) || !root.at("name").is_string())
            throw std::invalid_argument("Versão de arsenal não suportada");
        Loadout result;
        result.name = root.at("name").get<std::string>();
        FileKey(result.name);
        result.selected = static_cast<joaat_t>(ReadUnsigned(root.at("selected"), std::numeric_limits<joaat_t>::max()));
        const auto& weapons = root.at("weapons");
        if (!weapons.is_array() || weapons.size() > g_WeaponHashes.size()) throw std::invalid_argument("Lista de armas inválida");
        std::set<joaat_t> seen;
        for (const auto& entry : weapons)
        {
            if (version == 1) RequireFields(entry, {"hash", "ammo", "clip", "tint", "components"});
            else RequireFields(entry, {"hash", "ammo", "clip", "tint", "components", "camo_tints"});
            Weapon weapon;
            weapon.hash = static_cast<joaat_t>(ReadUnsigned(entry.at("hash"), std::numeric_limits<joaat_t>::max()));
            if (!KnownWeapon(weapon.hash) || !seen.insert(weapon.hash).second) throw std::invalid_argument("Arma desconhecida ou repetida no arsenal");
            weapon.ammo = static_cast<int>(ReadUnsigned(entry.at("ammo"), 1000000));
            weapon.clip = static_cast<int>(ReadUnsigned(entry.at("clip"), 10000));
            weapon.tint = static_cast<int>(ReadUnsigned(entry.at("tint"), 255));
            if (weapon.clip > weapon.ammo) throw std::invalid_argument("Carregador excede a munição total");
            const auto& components = entry.at("components");
            if (!components.is_array() || components.size() > 128) throw std::invalid_argument("Lista de componentes inválida");
            std::set<joaat_t> componentSet;
            for (const auto& component : components)
            {
                const auto hash = static_cast<joaat_t>(ReadUnsigned(component, std::numeric_limits<joaat_t>::max()));
                if (!KnownComponent(hash) || !componentSet.insert(hash).second) throw std::invalid_argument("Componente desconhecido ou repetido");
                weapon.components.push_back(hash);
            }
            if (version == 2)
            {
                const auto& tints = entry.at("camo_tints");
                if (!tints.is_array() || tints.size() > weapon.components.size()) throw std::invalid_argument("Lista de cores de camuflagem inválida");
                std::set<joaat_t> tintSet;
                for (const auto& tint : tints)
                {
                    RequireFields(tint, {"component", "color"});
                    const auto component = static_cast<joaat_t>(ReadUnsigned(tint.at("component"), std::numeric_limits<joaat_t>::max()));
                    const auto color = static_cast<int>(ReadUnsigned(tint.at("color"), CamoColorNames.size() - 1));
                    if (!componentSet.contains(component) || !KnownMk2Camo(weapon.hash, component) || !tintSet.insert(component).second)
                        throw std::invalid_argument("Cor exige uma camuflagem MkII única instalada na arma correspondente");
                    weapon.camoTints.push_back({component, color});
                }
            }
            result.weapons.push_back(std::move(weapon));
        }
        if (result.selected != "WEAPON_UNARMED"_J && !seen.contains(result.selected)) throw std::invalid_argument("Arma equipada não está no arsenal");
        return result;
    }
    inline nlohmann::json Serialize(const Loadout& loadout)
    {
        nlohmann::json weapons = nlohmann::json::array();
        for (const auto& weapon : loadout.weapons)
        {
            nlohmann::json camoTints = nlohmann::json::array();
            for (const auto& tint : weapon.camoTints) camoTints.push_back({{"component", tint.component}, {"color", tint.color}});
            weapons.push_back({{"hash", weapon.hash}, {"ammo", weapon.ammo}, {"clip", weapon.clip}, {"tint", weapon.tint},
                {"components", weapon.components}, {"camo_tints", std::move(camoTints)}});
        }
        nlohmann::json root = {{"version", 2}, {"name", loadout.name}, {"selected", loadout.selected}, {"weapons", std::move(weapons)}};
        Parse(root); // Saving is subject to the same validation as loading.
        return root;
    }
    inline std::pair<int, int> BoundedAmmo(int total, int clip, int maxTotal, int maxClip)
    {
        total = std::clamp(total, 0, std::max(0, maxTotal));
        return {total, std::clamp(clip, 0, std::min(total, std::max(0, maxClip)))};
    }
    template<typename ValidateWeapon, typename ValidateComponent>
    void ValidateForGame(const Loadout& loadout, ValidateWeapon validWeapon, ValidateComponent validComponent)
    {
        // Also revalidate callers that constructed a plan without using Parse.
        (void)Serialize(loadout);
        for (const auto& weapon : loadout.weapons)
        {
            if (!validWeapon(weapon)) throw std::invalid_argument("Arma ou pintura indisponível nesta versão do jogo");
            for (const auto component : weapon.components)
                if (!validComponent(weapon.hash, component)) throw std::invalid_argument("Componente incompatível com a arma");
        }
    }
}
