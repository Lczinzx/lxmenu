#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <iostream>
#include <set>
#include "../../src/game/backend/WeaponLoadout.hpp"

void check(bool ok, const char* name)
{
    if (!ok) throw std::runtime_error(name);
    std::cout << "PASS " << name << '\n';
}
template<typename F> bool rejects(F action)
{
    try { action(); } catch (const std::exception&) { return true; }
    return false;
}
int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    using namespace YimMenu;
    using namespace YimMenu::WeaponLoadout;
    const Weapon pistol{"WEAPON_PISTOL_MK2"_J, 144, 12, 31, {"COMPONENT_PISTOL_MK2_CLIP_02"_J, "COMPONENT_AT_PI_SUPP_02"_J}};
    const Weapon rifle{"WEAPON_CARBINERIFLE"_J, 320, 30, 3, {"COMPONENT_AT_AR_AFGRIP"_J}};
    const Loadout original{"Missões ç", pistol.hash, {pistol, rifle}};
    const auto root = Serialize(original);
    check(Parse(root) == original, "loadout JSON round trip preserves unsigned hashes components clip and tint");
    check(Parse(Serialize(Loadout{"Vazio", "WEAPON_UNARMED"_J, {}})).weapons.empty(), "empty unarmed loadout is explicitly representable");
    check(FileKey("../escape").find_first_not_of("0123456789abcdef") == std::string::npos
        && FileKey("A") != FileKey("a") && !FileKey("Missões ç").empty(), "encoded names cannot traverse folders or collide by Windows case");
    check(rejects([] { FileKey(" \t "); }) && rejects([] { FileKey(std::string(81, 'a')); })
        && rejects([] { FileKey(std::string("name\0tail", 9)); }), "blank overlong and control-byte names are rejected");
    std::set<joaat_t> componentHashes;
    bool unique = true;
    for (const auto id : ComponentIdentifiers) unique &= componentHashes.insert(Joaat(id)).second;
    check(unique && componentHashes.size() == ComponentIdentifiers.size() && componentHashes.size() > 400,
        "component catalog has unique identifiers and hashes");
    check(KnownComponent("COMPONENT_PISTOL_MK2_CLIP_INCENDIARY"_J) && KnownComponent("COMPONENT_HEAVYSNIPER_MK2_CAMO_IND_01"_J)
        && !KnownComponent(0), "real MK2 magazines and camo identifiers are known and zero is rejected");
    auto invalid = root; invalid["version"] = 3;
    check(rejects([&] { Parse(invalid); }), "unsupported schema version rejected");
    invalid = root; invalid["extra"] = true;
    check(rejects([&] { Parse(invalid); }), "unexpected fields rejected rather than silently ignored");
    invalid = root; invalid["weapons"].push_back(invalid["weapons"][0]);
    check(rejects([&] { Parse(invalid); }), "duplicate weapon rejected");
    invalid = root; invalid["weapons"][0]["hash"] = 0xFFFFFFFFFFFFFFFFULL;
    check(rejects([&] { Parse(invalid); }), "overflowing weapon hash rejected before narrowing");
    invalid = root; invalid["weapons"][0]["hash"] = "WEAPON_PISTOL_MK2"_J + 1;
    check(rejects([&] { Parse(invalid); }), "unknown weapon rejected");
    invalid = root; invalid["weapons"][0]["components"].push_back("COMPONENT_AT_PI_SUPP_02"_J);
    check(rejects([&] { Parse(invalid); }), "duplicate component rejected");
    invalid = root; invalid["weapons"][0]["components"][0] = 42;
    check(rejects([&] { Parse(invalid); }), "unknown component rejected");
    invalid = root; invalid["weapons"][0]["ammo"] = -1;
    check(rejects([&] { Parse(invalid); }), "negative ammunition rejected");
    invalid = root; invalid["weapons"][0]["ammo"] = 10.5;
    check(rejects([&] { Parse(invalid); }), "fractional ammunition rejected rather than truncated");
    invalid = root; invalid["weapons"][0]["ammo"] = true;
    check(rejects([&] { Parse(invalid); }), "boolean ammunition is not accepted as integer");
    invalid = root; invalid["weapons"][0]["clip"] = 145;
    check(rejects([&] { Parse(invalid); }), "clip larger than total rejected");
    invalid = root; invalid["weapons"][0]["tint"] = 256;
    check(rejects([&] { Parse(invalid); }), "out of range tint rejected");
    invalid = root; invalid["selected"] = "WEAPON_MINIGUN"_J;
    check(rejects([&] { Parse(invalid); }), "equipped weapon outside saved inventory rejected");
    check(BoundedAmmo(1000, 90, 200, 30) == std::pair(200, 30)
        && BoundedAmmo(2, 90, 200, 30) == std::pair(2, 2)
        && BoundedAmmo(-1, -1, 200, 30) == std::pair(0, 0)
        && BoundedAmmo(9, 9, -1, -1) == std::pair(0, 0), "ammo clamp respects current maximum reserve and clip capacity");
    int weaponChecks = 0, componentChecks = 0;
    ValidateForGame(original, [&](const auto&) { ++weaponChecks; return true; }, [&](joaat_t, joaat_t) { ++componentChecks; return true; });
    check(weaponChecks == 2 && componentChecks == 3, "game preflight validates every weapon and component");
    check(rejects([&] { ValidateForGame(original, [&](const auto& w) { return w.hash != rifle.hash; }, [](joaat_t, joaat_t) { return true; }); })
        && rejects([&] { ValidateForGame(original, [](const auto&) { return true; }, [](joaat_t, joaat_t) { return false; }); }),
        "unavailable game weapon and incompatible component reject the whole plan");
    const PedIdentity ped{7, 1234};
    check(ped.Matches(7, 1234) && !ped.Matches(8, 1234) && !ped.Matches(7, 5678) && !PedIdentity{}.Matches(0, 0),
        "identity guard distinguishes ped handle model and unavailable context");
    const auto path = std::filesystem::path(argv[1]) / (FileKey(original.name) + ".json");
    JsonArchive::WriteWithBackup(path, root);
    check(Parse(JsonArchive::Read(path)) == original, "atomic archive persists the validated loadout without a temporary target");
    auto revised = original; revised.weapons[0].tint = 4;
    JsonArchive::WriteWithBackup(path, Serialize(revised));
    auto backup = path; backup += L".bak";
    check(Parse(JsonArchive::Read(path)) == revised && Parse(JsonArchive::Read(backup)) == original,
        "loadout overwrite keeps previous valid arsenal as backup");
    auto broken = original; broken.weapons.back().components.push_back(0);
    check(rejects([&] { JsonArchive::WriteWithBackup(path, Serialize(broken)); }) && Parse(JsonArchive::Read(path)) == revised,
        "invalid save cannot overwrite the previous arsenal");

    constexpr auto bodyCamo = "COMPONENT_PISTOL_MK2_CAMO"_J;
    constexpr auto slideCamo = "COMPONENT_PISTOL_MK2_CAMO_SLIDE"_J;
    constexpr auto rifleCamo = "COMPONENT_CARBINERIFLE_MK2_CAMO"_J;
    check(CamoColorNames.size() == 32 && ValidCamoColor(0) && ValidCamoColor(31) && !ValidCamoColor(-1) && !ValidCamoColor(32),
        "component colors use the documented independent 0 through 31 palette");
    check(KnownMk2Camo(pistol.hash, bodyCamo) && KnownMk2Camo(pistol.hash, slideCamo)
        && !KnownMk2Camo(pistol.hash, rifleCamo) && !KnownMk2Camo(pistol.hash, "COMPONENT_AT_PI_SUPP_02"_J)
        && !KnownMk2Camo(rifle.hash, bodyCamo) && !KnownMk2Camo(pistol.hash, 42),
        "camo classification requires a real MkII component belonging to the matching weapon");
    auto legacy = root; legacy["version"] = 1;
    for (auto& entry : legacy["weapons"]) entry.erase("camo_tints");
    check(Parse(legacy) == original && Parse(legacy).weapons[0].camoTints.empty(),
        "v1 arsenals retain their exact previous fields and create no camo color override");
    check(Serialize(Parse(legacy))["version"] == 2 && Serialize(Parse(legacy))["weapons"][0]["camo_tints"].empty(),
        "saving a migrated v1 arsenal emits v2 without inventing component colors");
    auto colored = original;
    colored.weapons[0].components.push_back(bodyCamo);
    colored.weapons[0].components.push_back(slideCamo);
    colored.weapons[0].camoTints = {{bodyCamo, 0}, {slideCamo, 31}};
    const auto coloredRoot = Serialize(colored);
    check(coloredRoot["version"] == 2 && Parse(coloredRoot) == colored && colored.weapons[0].tint == original.weapons[0].tint,
        "v2 stores body and slide colors independently while preserving the primary weapon tint");
    invalid = coloredRoot; invalid["weapons"][0]["camo_tints"][0]["color"] = 32;
    check(rejects([&] { Parse(invalid); }), "camo color 32 is rejected before any game mutation");
    invalid = coloredRoot; invalid["weapons"][0]["camo_tints"][0]["color"] = -1;
    check(rejects([&] { Parse(invalid); }), "unavailable color sentinel is never accepted as a saved color");
    invalid = coloredRoot; invalid["weapons"][0]["camo_tints"][0]["color"] = 1.5;
    check(rejects([&] { Parse(invalid); }), "fractional camo color rejected rather than rounded");
    invalid = coloredRoot; invalid["weapons"][0]["camo_tints"][0]["color"] = true;
    check(rejects([&] { Parse(invalid); }), "boolean camo color rejected rather than coerced");
    invalid = coloredRoot; invalid["weapons"][0]["camo_tints"][1]["component"] = bodyCamo;
    check(rejects([&] { Parse(invalid); }), "duplicate camo tint records rejected");
    invalid = coloredRoot; invalid["weapons"][0]["camo_tints"][0]["component"] = "COMPONENT_AT_PI_SUPP_02"_J;
    check(rejects([&] { Parse(invalid); }), "attached non-camo accessory cannot receive a camo color");
    invalid = coloredRoot; invalid["weapons"][0]["components"].push_back(rifleCamo);
    invalid["weapons"][0]["camo_tints"][0]["component"] = rifleCamo;
    check(rejects([&] { Parse(invalid); }), "camo color belonging to a different MkII weapon rejected");
    invalid = coloredRoot; invalid["weapons"][0]["components"].erase(2);
    check(rejects([&] { Parse(invalid); }), "color for a camo absent from the installed component plan rejected");
    invalid = coloredRoot; invalid["weapons"][0].erase("camo_tints");
    check(rejects([&] { Parse(invalid); }), "v2 requires its explicit color list");
    invalid = legacy; invalid["weapons"][0]["camo_tints"] = nlohmann::json::array();
    check(rejects([&] { Parse(invalid); }), "v1 cannot silently accept an unexpected v2 color field");
    invalid = coloredRoot; invalid["weapons"][0]["camo_tints"][0]["component"] = 0xFFFFFFFFFFFFFFFFULL;
    check(rejects([&] { Parse(invalid); }), "overflowing camo component hash rejected before narrowing");
    int snapshotReads = 0;
    const auto readColor = [&] { ++snapshotReads; return 13; };
    check(SnapshotCamoTint(pistol.hash, bodyCamo, true, readColor) == 13 && snapshotReads == 1,
        "production snapshot helper reads the installed known camo color");
    snapshotReads = 0;
    check(SnapshotCamoTint(pistol.hash, bodyCamo, false, readColor) == -1
        && SnapshotCamoTint(pistol.hash, "COMPONENT_AT_PI_SUPP_02"_J, true, readColor) == -1
        && SnapshotCamoTint(rifle.hash, bodyCamo, true, readColor) == -1 && snapshotReads == 0,
        "snapshot never calls the color native for detached non-camo or mismatched components");
    check(SnapshotCamoTint(pistol.hash, bodyCamo, true, [] { return -1; }) == -1
        && SnapshotCamoTint(pistol.hash, bodyCamo, true, [] { return 32; }) == -1,
        "snapshot preserves unavailable component color instead of clamping it into the palette");
    snapshotReads = 0;
    auto captured = CaptureCamoTints(pistol.hash, {bodyCamo, "COMPONENT_AT_PI_SUPP_02"_J, slideCamo, rifleCamo}, [&](joaat_t component) {
        ++snapshotReads; return component == bodyCamo ? 4 : -1;
    });
    check(captured == std::vector<Weapon::CamoTint>{{bodyCamo, 4}} && snapshotReads == 2,
        "save capture omits unavailable colors and reads only matching installed camo components");
    int liveColor = 3, writes = 0;
    const auto writeColor = [&](int value) { ++writes; liveColor = value; };
    check(ApplyCamoTint(pistol.hash, bodyCamo, 31, [] { return true; }, [&] { return liveColor; }, writeColor) == CamoTintResult::Applied
        && liveColor == 31 && writes == 1, "production apply helper confirms the requested component color by readback");
    writes = 0; int availabilityCalls = 0;
    const auto available = [&] { ++availabilityCalls; return true; };
    check(ApplyCamoTint(pistol.hash, bodyCamo, 32, available, [&] { return liveColor; }, writeColor) == CamoTintResult::Invalid
        && ApplyCamoTint(pistol.hash, "COMPONENT_AT_PI_SUPP_02"_J, 2, available, [&] { return liveColor; }, writeColor) == CamoTintResult::Invalid
        && writes == 0 && availabilityCalls == 0, "invalid component or color cannot reach a game read or write callback");
    check(ApplyCamoTint(pistol.hash, bodyCamo, 2, [] { return false; }, [&] { throw std::runtime_error("unexpected read"); return 0; }, writeColor)
        == CamoTintResult::Unavailable && writes == 0, "stale or incompatible live context refuses color before reading or mutating");
    check(ApplyCamoTint(pistol.hash, bodyCamo, 2, [] { return true; }, [] { return -1; }, writeColor)
        == CamoTintResult::Unavailable && writes == 0, "detached getter sentinel prevents a component tint mutation");
    availabilityCalls = 0;
    check(ApplyCamoTint(pistol.hash, bodyCamo, 2, [&] { return ++availabilityCalls == 1; }, [] { return 3; }, writeColor)
        == CamoTintResult::Unavailable && writes == 0, "context is checked again immediately before component color dispatch");
    check(ApplyCamoTint(pistol.hash, bodyCamo, 2, [] { return true; }, [] { return 3; }, [&](int) { ++writes; })
        == CamoTintResult::Refused && writes == 1, "a silent setter refusal is reported by readback rather than declared applied");
    JsonArchive::WriteWithBackup(path, coloredRoot);
    check(Parse(JsonArchive::Read(path)) == colored && Parse(JsonArchive::Read(backup)) == revised,
        "v2 camo colors persist atomically while preserving the prior arsenal backup");
    auto recolored = colored; recolored.weapons[0].camoTints[0].color = 27;
    JsonArchive::WriteWithBackup(path, Serialize(recolored));
    check(Parse(JsonArchive::Read(path)) == recolored && Parse(JsonArchive::Read(backup)) == colored,
        "camo color overwrite retains the complete previous color state in backup");
    auto invalidColor = recolored; invalidColor.weapons[0].camoTints[0].color = 32;
    check(rejects([&] { JsonArchive::WriteWithBackup(path, Serialize(invalidColor)); }) && Parse(JsonArchive::Read(path)) == recolored,
        "invalid color save cannot overwrite an existing valid v2 arsenal");
    JsonArchive::WriteWithBackup(path, legacy);
    JsonArchive::WriteWithBackup(path, Serialize(Parse(JsonArchive::Read(path))));
    check(JsonArchive::Read(path)["version"] == 2 && JsonArchive::Read(backup) == legacy && Parse(JsonArchive::Read(path)) == original,
        "v1 migration keeps the original v1 archive as backup with no invented colors");
}
