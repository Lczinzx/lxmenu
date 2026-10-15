#include "WeaponWorkshop.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/frontend/SearchText.hpp"
#include "core/settings/Settings.hpp"
#include "game/backend/Self.hpp"
#include "game/backend/WeaponLoadout.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"
#include "misc/cpp/imgui_stdlib.h"
#include <cstdio>
#include <mutex>

namespace YimMenu::Submenus
{
    namespace
    {
        namespace Loadouts = WeaponLoadout;
        struct ComponentView
        {
            joaat_t hash;
            std::string name;
            std::string identifier;
            bool installed;
            int camoTint = -1;
        };
        struct WeaponSnapshot
        {
            Loadouts::PedIdentity ped;
            joaat_t weapon = 0;
            std::string name;
            int ammo = 0, clip = 0, maxAmmo = 0, maxClip = 0, tint = 0, tintCount = 0;
            bool hasClip = false;
            std::vector<ComponentView> components;
            std::uint64_t revision = 0;
        };
        std::string HexHash(joaat_t hash)
        {
            char buffer[24]{};
            std::snprintf(buffer, sizeof(buffer), "0x%08X", hash);
            return buffer;
        }
        bool CurrentPed(const Loadouts::PedIdentity& expected)
        {
            if (!g_Running || expected.handle == 0 || NETWORK::NETWORK_IS_IN_TRANSITION() || STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS()
                || PLAYER::PLAYER_PED_ID() != expected.handle
                || !ENTITY::DOES_ENTITY_EXIST(expected.handle) || ENTITY::IS_ENTITY_DEAD(expected.handle, false)) return false;
            return expected.Matches(expected.handle, ENTITY::GET_ENTITY_MODEL(expected.handle));
        }
        void RequirePed(const Loadouts::PedIdentity& expected)
        {
            if (!CurrentPed(expected)) throw std::runtime_error("O personagem mudou ou não está disponível. Atualize a oficina.");
        }
        void RequireWeapon(const WeaponSnapshot& expected)
        {
            RequirePed(expected.ped);
            if (!Loadouts::KnownWeapon(expected.weapon) || WEAPON::GET_SELECTED_PED_WEAPON(expected.ped.handle) != expected.weapon
                || !WEAPON::HAS_PED_GOT_WEAPON(expected.ped.handle, expected.weapon, false))
                throw std::runtime_error("A arma equipada mudou. Atualize a oficina antes de aplicar.");
        }
        std::string WeaponName(joaat_t hash)
        {
            for (const auto& label : Loadouts::WeaponLabels)
                if (label.hash == hash)
                {
                    const auto* translated = HUD::GET_FILENAME_FOR_AUDIO_CONVERSATION(label.key.data());
                    if (translated && *translated && std::string_view(translated) != "NULL") return translated;
                    break;
                }
            return "Arma " + HexHash(hash);
        }
        std::string ComponentName(std::string_view id)
        {
            if (id.find("_CLIP_ARMORPIERCING") != id.npos) return "Munição perfurante";
            if (id.find("_CLIP_EXPLOSIVE") != id.npos) return "Munição explosiva";
            if (id.find("_CLIP_HOLLOWPOINT") != id.npos) return "Munição de ponta oca";
            if (id.find("_CLIP_INCENDIARY") != id.npos) return "Munição incendiária";
            if (id.find("_CLIP_TRACER") != id.npos) return "Munição traçante";
            if (id.find("_CLIP_FMJ") != id.npos) return "Munição FMJ";
            if (id.ends_with("_CLIP_01")) return "Carregador padrão";
            if (id.ends_with("_CLIP_02")) return "Carregador estendido";
            if (id.ends_with("_CLIP_03")) return "Carregador de alta capacidade";
            if (const auto pos = id.find("_CAMO"); pos != id.npos)
            {
                auto variant = std::string(id.substr(pos + 5));
                if (variant.empty()) return "Camuflagem digital";
                if (variant == "_SLIDE") return "Camuflagem digital da corrediça";
                return "Camuflagem " + variant.substr(1);
            }
            if (const auto pos = id.find("_VARMOD"); pos != id.npos)
                return "Acabamento " + std::string(id.substr(pos + 7));
            if (id.find("_SUPP") != id.npos) return "Supressor " + std::string(id.substr(id.rfind('_') + 1));
            if (id.find("_FLSH") != id.npos || id.find("_LIGHT") != id.npos) return "Lanterna " + std::string(id.substr(id.rfind('_') + 1));
            if (id.find("_AFGRIP") != id.npos) return "Empunhadura " + std::string(id.substr(id.rfind('_') + 1));
            if (id.find("_SCOPE_NV") != id.npos) return "Luneta de visão noturna";
            if (id.find("_SCOPE_THERMAL") != id.npos) return "Luneta térmica";
            if (id.find("_SCOPE") != id.npos) return "Luneta " + std::string(id.substr(id.find("_SCOPE") + 7));
            if (id.find("_SIGHT") != id.npos || id.find("_RAIL") != id.npos) return "Mira " + std::string(id.substr(id.rfind('_') + 1));
            if (id.find("_BARREL_01") != id.npos) return "Cano padrão";
            if (id.find("_BARREL_02") != id.npos) return "Cano pesado";
            if (id.find("_MUZZLE_") != id.npos) return "Freio de boca " + std::string(id.substr(id.rfind('_') + 1));
            if (id.find("_COMP") != id.npos && id.find("COMPONENT_AT_PI_COMP") == 0) return "Compensador " + std::string(id.substr(id.rfind('_') + 1));
            return "Componente " + std::string(id.substr(10));
        }
        int MaxAmmo(int ped, joaat_t hash)
        {
            int result = 0;
            const auto type = WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(ped, hash);
            if (type && WEAPON::GET_MAX_AMMO_BY_TYPE(ped, type, &result)) return std::clamp(result, 0, 1000000);
            return WEAPON::GET_MAX_AMMO(ped, hash, &result) ? std::clamp(result, 0, 1000000) : 0;
        }
        int TotalAmmo(int ped, joaat_t hash)
        {
            const auto type = WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(ped, hash);
            const auto total = type ? WEAPON::GET_PED_AMMO_BY_TYPE(ped, type) : WEAPON::GET_AMMO_IN_PED_WEAPON(ped, hash);
            return std::clamp(total, 0, 1000000);
        }
        void SetAmmoPool(int ped, joaat_t hash, int total)
        {
            const auto type = WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(ped, hash);
            if (type) WEAPON::SET_PED_AMMO_BY_TYPE(ped, type, total);
            else WEAPON::SET_PED_AMMO(ped, hash, total, false);
        }
        bool SetClip(int ped, joaat_t hash, int requested, bool allowReload)
        {
            int current = 0;
            if (!WEAPON::GET_AMMO_IN_CLIP(ped, hash, &current)) return true;
            WEAPON::SET_AMMO_IN_CLIP(ped, hash, requested);
            if (WEAPON::GET_AMMO_IN_CLIP(ped, hash, &current) && current == requested) return true;
            const auto fullClip = std::min(TotalAmmo(ped, hash), std::max(0, WEAPON::GET_MAX_AMMO_IN_CLIP(ped, hash, true)));
            // MK2 ammo can ignore direct clip writes. Completing a full clip
            // uses a real reload; partial counts are never reported as applied
            // unless the game's readback confirms them.
            if (allowReload && requested == fullClip && requested > current && WEAPON::GET_SELECTED_PED_WEAPON(ped) == hash)
            {
                if (WEAPON::MAKE_PED_RELOAD(ped)) WEAPON::REFILL_AMMO_INSTANTLY(ped);
                if (WEAPON::GET_AMMO_IN_CLIP(ped, hash, &current) && current == requested) return true;
            }
            return false;
        }
        WeaponSnapshot CaptureSnapshot()
        {
            WeaponSnapshot result;
            auto ped = Self::GetPed();
            if (!ped || !ped.IsValid()) return result;
            result.ped = {ped.GetHandle(), ped.GetModel()};
            if (!CurrentPed(result.ped)) return {};
            result.weapon = WEAPON::GET_SELECTED_PED_WEAPON(result.ped.handle);
            result.name = WeaponName(result.weapon);
            if (!Loadouts::KnownWeapon(result.weapon) || !WEAPON::HAS_PED_GOT_WEAPON(result.ped.handle, result.weapon, false)) return result;
            result.ammo = TotalAmmo(result.ped.handle, result.weapon);
            result.hasClip = WEAPON::GET_AMMO_IN_CLIP(result.ped.handle, result.weapon, &result.clip);
            result.clip = std::clamp(result.clip, 0, std::min(result.ammo, 10000));
            result.maxAmmo = MaxAmmo(result.ped.handle, result.weapon);
            result.maxClip = std::clamp(WEAPON::GET_MAX_AMMO_IN_CLIP(result.ped.handle, result.weapon, true), 0, 10000);
            result.tint = WEAPON::GET_PED_WEAPON_TINT_INDEX(result.ped.handle, result.weapon);
            result.tintCount = std::clamp(WEAPON::GET_WEAPON_TINT_COUNT(result.weapon), 0, 256);
            for (const auto identifier : Loadouts::ComponentIdentifiers)
            {
                const auto hash = Joaat(identifier);
                if (WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(result.weapon, hash))
                {
                    const bool installed = WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(result.ped.handle, result.weapon, hash);
                    const int camoTint = Loadouts::SnapshotCamoTint(result.weapon, hash, installed, [&] {
                        return WEAPON::GET_PED_WEAPON_COMPONENT_TINT_INDEX(result.ped.handle, result.weapon, hash);
                    });
                    result.components.push_back({hash, ComponentName(identifier), std::string(identifier), installed, camoTint});
                }
            }
            return result;
        }
        std::filesystem::path LoadoutFolder()
        {
            auto folder = std::filesystem::path(Settings::GetFilePath()).parent_path() / "weapon_loadouts";
            std::filesystem::create_directories(folder);
            return folder;
        }
        using SavedFile = std::pair<std::string, std::string>;
        std::vector<SavedFile> ReadFiles()
        {
            std::vector<SavedFile> result;
            for (const auto& file : std::filesystem::directory_iterator(LoadoutFolder()))
            {
                if (!file.is_regular_file() || file.path().extension() != ".json") continue;
                try
                {
                    const auto loadout = Loadouts::Parse(JsonArchive::Read(file.path()));
                    const auto key = Loadouts::FileKey(loadout.name);
                    if (file.path().stem().string() == key) result.emplace_back(loadout.name, key);
                }
                catch (const std::exception&) {} // Invalid files are never offered as applicable loadouts.
            }
            std::ranges::sort(result);
            return result;
        }
        struct WorkshopState
        {
            std::mutex mutex;
            std::atomic<bool> busy{false};
            WeaponSnapshot snapshot;
            std::vector<SavedFile> files;
            std::string message;
            void Queue(std::function<std::string()> action = {}, bool refreshFiles = false)
            {
                if (!g_Running || busy.exchange(true)) return;
                try { FiberPool::Push([this, action = std::move(action), refreshFiles] {
                    std::string result;
                    WeaponSnapshot updated;
                    std::optional<std::vector<SavedFile>> updatedFiles;
                    try
                    {
                        if (g_Running)
                        {
                            if (action) result = action();
                        }
                    }
                    catch (const std::exception& e) { result = e.what(); }
                    try
                    {
                        if (g_Running)
                        {
                            updated = CaptureSnapshot();
                            if (refreshFiles) updatedFiles = ReadFiles();
                        }
                    }
                    catch (const std::exception& e) { if (result.empty()) result = e.what(); }
                    {
                        std::lock_guard lock(mutex);
                        const bool changedWeapon = !snapshot.ped.Matches(updated.ped.handle, updated.ped.model) || snapshot.weapon != updated.weapon;
                        // Polling must not erase a number the user has typed
                        // while preparing to click Apply.
                        updated.revision = snapshot.revision + (action || changedWeapon ? 1 : 0);
                        snapshot = std::move(updated);
                        if (updatedFiles) files = std::move(*updatedFiles);
                        if (!result.empty()) message = std::move(result);
                    }
                    busy = false;
                }); }
                catch (const std::exception& e)
                {
                    { std::lock_guard lock(mutex); message = e.what(); }
                    busy = false;
                }
            }
        };
        void SetAmmo(const WeaponSnapshot& expected, int total, int clip)
        {
            RequireWeapon(expected);
            const auto [boundedTotal, boundedClip] = Loadouts::BoundedAmmo(total, clip, MaxAmmo(expected.ped.handle, expected.weapon),
                WEAPON::GET_MAX_AMMO_IN_CLIP(expected.ped.handle, expected.weapon, true));
            SetAmmoPool(expected.ped.handle, expected.weapon, boundedTotal);
            if (expected.hasClip && !SetClip(expected.ped.handle, expected.weapon, boundedClip, true))
                throw std::runtime_error("Munição enviada ao jogo; o carregador não confirmou essa quantidade. Use a recarga no jogo para munição especial.");
        }
        Loadouts::Loadout CaptureLoadout(const Loadouts::PedIdentity& ped, const std::string& name)
        {
            Loadouts::FileKey(name);
            RequirePed(ped);
            Loadouts::Loadout result{name, WEAPON::GET_SELECTED_PED_WEAPON(ped.handle), {}};
            for (const auto hash : g_WeaponHashes)
            {
                RequirePed(ped);
                if (!Loadouts::KnownWeapon(hash) || !WEAPON::IS_WEAPON_VALID(hash) || !WEAPON::HAS_PED_GOT_WEAPON(ped.handle, hash, false)) continue;
                Loadouts::Weapon weapon;
                weapon.hash = hash;
                weapon.ammo = TotalAmmo(ped.handle, hash);
                WEAPON::GET_AMMO_IN_CLIP(ped.handle, hash, &weapon.clip);
                weapon.clip = std::clamp(weapon.clip, 0, std::min(weapon.ammo, 10000));
                weapon.tint = std::clamp(WEAPON::GET_PED_WEAPON_TINT_INDEX(ped.handle, hash), 0, 255);
                for (const auto identifier : Loadouts::ComponentIdentifiers)
                {
                    const auto component = Joaat(identifier);
                    if (WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(hash, component) && WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(ped.handle, hash, component))
                        weapon.components.push_back(component);
                }
                weapon.camoTints = Loadouts::CaptureCamoTints(hash, weapon.components, [ped, hash](joaat_t component) {
                    return WEAPON::GET_PED_WEAPON_COMPONENT_TINT_INDEX(ped.handle, hash, component);
                });
                result.weapons.push_back(std::move(weapon));
                ScriptMgr::Yield();
            }
            RequirePed(ped);
            if (!std::ranges::any_of(result.weapons, [&](const auto& w) { return w.hash == result.selected; })) result.selected = "WEAPON_UNARMED"_J;
            return result;
        }
        struct ApplyLoadoutResult { int clips = 0; int camoTints = 0; };
        Loadouts::CamoTintResult SetCamoTint(const Loadouts::PedIdentity& ped, joaat_t weapon, joaat_t component, int color, bool requireSelected)
        {
            return Loadouts::ApplyCamoTint(weapon, component, color,
                [ped, weapon, component, requireSelected] {
                    return CurrentPed(ped) && (!requireSelected || WEAPON::GET_SELECTED_PED_WEAPON(ped.handle) == weapon)
                        && WEAPON::HAS_PED_GOT_WEAPON(ped.handle, weapon, false)
                        && WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(weapon, component)
                        && WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(ped.handle, weapon, component);
                },
                [ped, weapon, component] { return WEAPON::GET_PED_WEAPON_COMPONENT_TINT_INDEX(ped.handle, weapon, component); },
                [ped, weapon, component](int tint) { WEAPON::SET_PED_WEAPON_COMPONENT_TINT_INDEX(ped.handle, weapon, component, tint); });
        }
        ApplyLoadoutResult ApplyLoadout(const Loadouts::PedIdentity& ped, const Loadouts::Loadout& loadout, bool replace)
        {
            RequirePed(ped);
            Loadouts::ValidateForGame(loadout,
                [](const auto& weapon) {
                    const auto tints = WEAPON::GET_WEAPON_TINT_COUNT(weapon.hash);
                    return WEAPON::IS_WEAPON_VALID(weapon.hash) && weapon.tint >= 0
                        && (tints > 0 ? weapon.tint < tints : weapon.tint == 0);
                },
                [](joaat_t weapon, joaat_t component) { return static_cast<bool>(WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(weapon, component)); });
            RequirePed(ped);
            // No yields between successful preflight and mutations: a pending
            // action cannot resume later against a replaced player character.
            if (replace) WEAPON::REMOVE_ALL_PED_WEAPONS(ped.handle, false);
            ApplyLoadoutResult result;
            for (const auto& weapon : loadout.weapons)
            {
                WEAPON::GIVE_WEAPON_TO_PED(ped.handle, weapon.hash, 0, false, false);
                for (const auto identifier : Loadouts::ComponentIdentifiers)
                {
                    const auto component = Joaat(identifier);
                    if (WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(weapon.hash, component)
                        && WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(ped.handle, weapon.hash, component)
                        && std::ranges::find(weapon.components, component) == weapon.components.end())
                        WEAPON::REMOVE_WEAPON_COMPONENT_FROM_PED(ped.handle, weapon.hash, component);
                }
                for (const auto component : weapon.components)
                    if (!WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(ped.handle, weapon.hash, component))
                        WEAPON::GIVE_WEAPON_COMPONENT_TO_PED(ped.handle, weapon.hash, component);
                if (WEAPON::GET_WEAPON_TINT_COUNT(weapon.hash) > 0) WEAPON::SET_PED_WEAPON_TINT_INDEX(ped.handle, weapon.hash, weapon.tint);
                // v1 parses to an empty color list and performs no component
                // color writes. v2 restores only explicit attached camo colors.
                for (const auto& tint : weapon.camoTints)
                    if (SetCamoTint(ped, weapon.hash, tint.component, tint.color, false) != Loadouts::CamoTintResult::Applied) ++result.camoTints;
            }
            // Components can change ammo type. Apply totals only after every
            // weapon's components have been restored; shared ammo pools remain
            // governed by GTA, rather than adding each weapon's ammo twice.
            for (const auto& weapon : loadout.weapons)
            {
                const auto [total, clip] = Loadouts::BoundedAmmo(weapon.ammo, weapon.clip, MaxAmmo(ped.handle, weapon.hash),
                    WEAPON::GET_MAX_AMMO_IN_CLIP(ped.handle, weapon.hash, true));
                SetAmmoPool(ped.handle, weapon.hash, total);
                if (!SetClip(ped.handle, weapon.hash, clip, false)) ++result.clips;
            }
            WEAPON::SET_CURRENT_PED_WEAPON(ped.handle, loadout.selected, true);
            for (const auto& weapon : loadout.weapons)
            {
                if (!WEAPON::HAS_PED_GOT_WEAPON(ped.handle, weapon.hash, false)) throw std::runtime_error("O jogo recusou parte do arsenal. A aplicação ficou parcial.");
                for (const auto component : weapon.components)
                    if (!WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(ped.handle, weapon.hash, component))
                        throw std::runtime_error("O jogo recusou componentes do arsenal. A aplicação ficou parcial.");
            }
            return result;
        }
        void DrawWorkshop()
        {
            static WorkshopState ui;
            static std::string name, selectedFile, componentQuery;
            static int totalInput = 0, clipInput = 0, tintInput = 0;
            static bool replace = false;
            static std::uint64_t inputRevision = 0;
            static auto nextRefresh = std::chrono::steady_clock::time_point{};
            static bool first = true;
            if (std::chrono::steady_clock::now() >= nextRefresh && !ui.busy)
            {
                nextRefresh = std::chrono::steady_clock::now() + std::chrono::seconds(2);
                ui.Queue({}, first);
                first = false;
            }
            WeaponSnapshot snapshot;
            std::vector<SavedFile> files;
            std::string message;
            { std::lock_guard lock(ui.mutex); snapshot = ui.snapshot; files = ui.files; message = ui.message; }
            if (inputRevision != snapshot.revision && !ImGui::IsAnyItemActive())
            {
                totalInput = snapshot.ammo; clipInput = snapshot.clip; tintInput = snapshot.tint;
                inputRevision = snapshot.revision;
            }
            ImGui::TextWrapped("Equipe a arma no jogo para editar componentes, pintura e munição. O arsenal local guarda as armas do catálogo conhecido, com seus acessórios.");
            ImGui::BeginDisabled(ui.busy);
            if (ImGui::Button("Atualizar arma e arquivos")) ui.Queue({}, true);
            if (snapshot.ped.handle == 0) ImGui::TextWrapped("Personagem indisponível.");
            else ImGui::TextWrapped("Equipada: %s", snapshot.name.c_str());
            ImGui::BeginDisabled(!Loadouts::KnownWeapon(snapshot.weapon));
            if (ImGui::CollapsingHeader("Munição e pintura", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::Text("Munição total: %d / %d | Carregador: %d / %d", snapshot.ammo, snapshot.maxAmmo, snapshot.clip, snapshot.maxClip);
                ImGui::InputInt("Total desejado", &totalInput);
                if (snapshot.hasClip) ImGui::InputInt("No carregador", &clipInput);
                if (ImGui::Button("Aplicar munição"))
                    ui.Queue([snapshot, total = totalInput, clip = clipInput] { SetAmmo(snapshot, total, clip); return std::string("Munição aplicada dentro dos limites atuais da arma."); });
                ImGui::SameLine();
                if (ImGui::Button("Abastecer arma equipada"))
                    ui.Queue([snapshot] {
                        RequireWeapon(snapshot);
                        SetAmmo(snapshot, MaxAmmo(snapshot.ped.handle, snapshot.weapon), WEAPON::GET_MAX_AMMO_IN_CLIP(snapshot.ped.handle, snapshot.weapon, true));
                        return std::string("Arma abastecida.");
                    });
                if (snapshot.hasClip && ImGui::Button("Completar só o carregador"))
                    ui.Queue([snapshot] {
                        RequireWeapon(snapshot);
                        SetAmmo(snapshot, TotalAmmo(snapshot.ped.handle, snapshot.weapon),
                            WEAPON::GET_MAX_AMMO_IN_CLIP(snapshot.ped.handle, snapshot.weapon, true));
                        return std::string("Carregador completado usando a munição disponível.");
                    });
                if (snapshot.hasClip && ImGui::Button("Recarregar arma no jogo"))
                    ui.Queue([snapshot] {
                        RequireWeapon(snapshot);
                        if (!WEAPON::MAKE_PED_RELOAD(snapshot.ped.handle)) throw std::runtime_error("O jogo não iniciou a recarga neste momento.");
                        return std::string("Recarga solicitada ao jogo.");
                    });
                ImGui::BeginDisabled(snapshot.tintCount == 0);
                ImGui::SliderInt("Pintura", &tintInput, 0, std::max(0, snapshot.tintCount - 1));
                if (ImGui::Button("Aplicar pintura"))
                    ui.Queue([snapshot, tint = tintInput] {
                        RequireWeapon(snapshot);
                        if (tint < 0 || tint >= WEAPON::GET_WEAPON_TINT_COUNT(snapshot.weapon)) throw std::runtime_error("Pintura indisponível para esta arma.");
                        WEAPON::SET_PED_WEAPON_TINT_INDEX(snapshot.ped.handle, snapshot.weapon, tint);
                        return std::string("Pintura aplicada.");
                    });
                ImGui::EndDisabled();
            }
            if (ImGui::CollapsingHeader("Componentes compatíveis", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::InputTextWithHint("##weaponComponentSearch", "Filtrar componentes", &componentQuery);
                if (snapshot.components.empty()) ImGui::TextWrapped("Nenhum componente compatível neste catálogo.");
                for (const auto& component : snapshot.components)
                {
                    if (!MatchesSearch(component.name + " " + component.identifier, componentQuery)) continue;
                    ImGui::PushID(static_cast<int>(component.hash));
                    bool installed = component.installed;
                    if (ImGui::Checkbox(component.name.c_str(), &installed))
                        ui.Queue([snapshot, hash = component.hash, install = installed] {
                            RequireWeapon(snapshot);
                            if (!Loadouts::KnownComponent(hash) || !WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(snapshot.weapon, hash)) throw std::runtime_error("Componente incompatível.");
                            if (install) WEAPON::GIVE_WEAPON_COMPONENT_TO_PED(snapshot.ped.handle, snapshot.weapon, hash);
                            else WEAPON::REMOVE_WEAPON_COMPONENT_FROM_PED(snapshot.ped.handle, snapshot.weapon, hash);
                            if (static_cast<bool>(WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(snapshot.ped.handle, snapshot.weapon, hash)) != install)
                                throw std::runtime_error("O jogo recusou a alteração do componente.");
                            return std::string("Componente atualizado.");
                        });
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", component.identifier.c_str());
                    ImGui::PopID();
                }
            }
            if (ImGui::CollapsingHeader("Cor da camuflagem MkII", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::TextWrapped("A cor da camuflagem é independente da pintura principal. Instale um padrão compatível nos componentes acima para escolher sua cor.");
                int attachedCamos = 0;
                for (const auto& component : snapshot.components)
                {
                    if (!component.installed || !Loadouts::KnownMk2Camo(snapshot.weapon, component.hash)) continue;
                    ++attachedCamos;
                    ImGui::PushID(static_cast<int>(component.hash));
                    ImGui::TextUnformatted(component.name.c_str());
                    if (Loadouts::ValidCamoColor(component.camoTint))
                    {
                        if (ImGui::BeginCombo("Cor##camoTint", Loadouts::CamoColorNames[component.camoTint]))
                        {
                            for (int color = 0; color < static_cast<int>(Loadouts::CamoColorNames.size()); ++color)
                                if (ImGui::Selectable(Loadouts::CamoColorNames[color], component.camoTint == color))
                                    ui.Queue([snapshot, hash = component.hash, color] {
                                        RequireWeapon(snapshot);
                                        const auto result = SetCamoTint(snapshot.ped, snapshot.weapon, hash, color, true);
                                        if (result == Loadouts::CamoTintResult::Unavailable)
                                            throw std::runtime_error("A camuflagem mudou ou sua cor está indisponível. Atualize a oficina.");
                                        if (result != Loadouts::CamoTintResult::Applied)
                                            throw std::runtime_error("O jogo não confirmou a cor da camuflagem.");
                                        return std::string("Cor da camuflagem confirmada pelo jogo.");
                                    });
                            ImGui::EndCombo();
                        }
                    }
                    else ImGui::TextDisabled("Cor indisponível neste componente.");
                    ImGui::PopID();
                }
                if (!attachedCamos) ImGui::TextWrapped("Nenhuma camuflagem MkII instalada na arma equipada.");
            }
            ImGui::EndDisabled();
            if (ImGui::CollapsingHeader("Arsenais locais", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::InputTextWithHint("Nome##weaponLoadout", "Nome do arsenal", &name);
                ImGui::BeginDisabled(snapshot.ped.handle == 0);
                if (ImGui::Button("Salvar arsenal atual"))
                    ui.Queue([ped = snapshot.ped, savedName = name] {
                        const auto loadout = CaptureLoadout(ped, savedName);
                        JsonArchive::WriteWithBackup(LoadoutFolder() / (Loadouts::FileKey(savedName) + ".json"), Loadouts::Serialize(loadout));
                        return "Arsenal salvo: " + savedName;
                    }, true);
                ImGui::EndDisabled();
                if (ImGui::BeginListBox("Arsenais salvos"))
                {
                    for (const auto& [label, key] : files)
                        if (ImGui::Selectable(label.c_str(), selectedFile == key)) selectedFile = key;
                    ImGui::EndListBox();
                }
                ImGui::Checkbox("Substituir armas atuais ao carregar", &replace);
                ImGui::TextWrapped("Desmarcado: acrescenta o arsenal e restaura as armas do arquivo. Marcado: remove as armas atuais antes de aplicar. Arsenais novos incluem a cor das camuflagens; arsenais antigos continuam disponíveis. A munição compartilhada segue as regras do jogo; desbloqueios de loja não são salvos.");
                ImGui::BeginDisabled(snapshot.ped.handle == 0 || selectedFile.empty());
                if (ImGui::Button("Aplicar arsenal selecionado"))
                    ui.Queue([ped = snapshot.ped, key = selectedFile, replaceExisting = replace] {
                        if (key.empty() || key.size() > 160 || key.find_first_not_of("0123456789abcdef") != key.npos) throw std::runtime_error("Seleção de arsenal inválida.");
                        const auto loadout = Loadouts::Parse(JsonArchive::Read(LoadoutFolder() / (key + ".json")));
                        if (Loadouts::FileKey(loadout.name) != key) throw std::runtime_error("Nome do arquivo de arsenal inválido.");
                        const auto result = ApplyLoadout(ped, loadout, replaceExisting);
                        if (result.clips || result.camoTints)
                        {
                            std::string message = "Arsenal aplicado parcialmente.";
                            if (result.clips) message += " " + std::to_string(result.clips)
                                + " carregadores não confirmaram os valores salvos. Use a recarga no jogo para munição especial.";
                            if (result.camoTints) message += " " + std::to_string(result.camoTints)
                                + " cores de camuflagem não foram confirmadas.";
                            return message;
                        }
                        return "Arsenal aplicado: " + loadout.name;
                    });
                ImGui::EndDisabled();
            }
            ImGui::EndDisabled();
            if (ui.busy) ImGui::TextUnformatted("Atualizando oficina...");
            if (!message.empty()) ImGui::TextWrapped("%s", message.c_str());
        }
        class WeaponWorkshopItem final : public UIItem
        {
        public:
            WeaponWorkshopItem() { m_SearchLabel = "Componentes, pintura, munição e arsenais locais de armas"; }
            void Draw() override { DrawWorkshop(); }
        };
    }
    std::shared_ptr<Category> BuildWeaponWorkshopMenu()
    {
        auto category = std::make_shared<Category>("Oficina de armas");
        category->AddItem(std::make_shared<WeaponWorkshopItem>());
        return category;
    }
}
