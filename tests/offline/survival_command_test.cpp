#include <algorithm>
#include <atomic>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <vector>
#include "../../src/core/commands/Command.hpp"
#include "../../src/core/commands/Commands.hpp"
#include "../../src/core/frontend/Localization.hpp"

namespace YimMenu
{
    std::atomic<bool> g_Running{true};
    Command::Command(std::string name, std::string label, std::string description, int)
        : m_Name(name), m_Label(label), m_Description(description), m_Hash(Joaat(name)) { Commands::AddCommand(this); }
    void Command::Call() { OnCall(); }
    void Command::MarkDirty() {}
    IStateSerializer::IStateSerializer(const std::string& name) : m_SerComponentName(name), m_IsDirty(false) {}
    Commands::Commands() : IStateSerializer("test") {}
    void Commands::SaveStateImpl(nlohmann::json&) {}
    void Commands::LoadStateImpl(nlohmann::json&) {}
    void Commands::AddCommandImpl(Command* command) { m_Commands[command->GetHash()] = command; }
    Command* Commands::GetCommandImpl(joaat_t hash)
    {
        const auto found = m_Commands.find(hash);
        return found == m_Commands.end() ? nullptr : found->second;
    }
    void Commands::AddBoolCommandImpl(BoolCommand* command) { m_BoolCommands.push_back(command); }
    void Commands::AddLoopedCommandImpl(LoopedCommand* command) { m_LoopedCommands.push_back(command); }
}
namespace YimMenu::Localization { const char* Text(const char* text) { return text; } }
#include "../../src/core/commands/BoolCommand.cpp"
#include "../../src/core/commands/LoopedCommand.cpp"
#include "../../src/core/commands/IntCommand.cpp"
#include "../../src/core/commands/ListCommand.cpp"
#include "../../src/game/features/self/LXSurvival.cpp"

namespace Test = YimMenu::SurvivalTest;
using namespace YimMenu;
using namespace YimMenu::Features;
void Check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}
void Drain()
{
    while (!FiberPool::jobs.empty()) FiberPool::RunNext();
}
void Tick() { g_LXSurvivalService.Tick(); }
void Reset()
{
    g_Running = true;
    _LXAutoHeal.SetState(false); _LXAutoArmor.SetState(false); _LXHealArmor.SetState(false); Drain(); Tick();
    _LXHealMode.SetState(0); _LXHealTrigger.SetState(35); _LXHealTarget.SetState(100); _LXHealPoints.SetState(5);
    _LXHealInterval.SetState(60000); _LXHealCooldown.SetState(1000);
    _LXArmorTrigger.SetState(20); _LXArmorTarget.SetState(100); _LXArmorCooldown.SetState(60000); Drain();
    Test::Reset();
}
int main()
{
    Check(Test::reads == 0 && Test::writes.empty(), "real survival command registration never reads or writes game natives");
    Check(!_LXAutoHeal.GetState() && !_LXAutoArmor.GetState() && !_LXHealArmor.GetState(), "all new user toggles are off by default");
    Check(Commands::GetCommand("lxautoheal"_J) == &_LXAutoHeal && Commands::GetCommand("lxautoarmor"_J) == &_LXAutoArmor
        && Commands::GetCommand("lxautohealmode"_J) == &_LXHealMode && !g_LXSurvivalService.ShouldSaveState(),
        "real registered controls retain stable command metadata while internal service is not persisted");
    Tick();
    Check(Test::reads == 0 && Test::writes.empty(), "disabled survival service never touches game natives");
    Reset(); _LXAutoHeal.SetState(true);
    Tick();
    Check(Test::reads == 0 && Test::writes.empty(), "pending toggle waits for the normal script fiber transition");
    Drain(); Tick();
    Check(Test::writes.size() == 1 && !Test::writes[0].armor && Test::writes[0].ped == 7 && Test::health == 200,
        "actual instant heal writes only the current local ped and leaves armor alone");
    Test::health = 130; Tick();
    Check(Test::writes.size() == 1, "actual service throttles a repeated instant attempt");

    Reset(); _LXHealMode.SetState(1); _LXHealPoints.SetState(9); _LXAutoHeal.SetState(true); Drain(); Tick();
    Check(Test::health == 139 && Test::writes.size() == 1, "actual progressive mode dispatches the configured health increment");
    _LXAutoHeal.SetState(false); Drain(); Tick();
    Test::health = 140; _LXAutoHeal.SetState(true); Drain(); Tick();
    Check(Test::writes.size() == 1, "disabling and reenabling cancels a progressive cycle above its trigger");

    Reset(); _LXHealMode.SetState(1); _LXHealInterval.SetState(50); _LXAutoHeal.SetState(true); Drain(); Tick();
    _LXAutoHeal.SetState(false); Drain();
    _LXAutoHeal.SetState(true); Drain();
    Test::health = 140;
    std::this_thread::sleep_for(std::chrono::milliseconds(70));
    Tick();
    Check(Test::writes.size() == 1 && Test::health == 140,
        "completed disable and reenable cancel the old healing cycle even without an intermediate service tick");

    Reset(); Test::maximumHealth = 175; Test::health = 120;
    _LXHealTrigger.SetState(50); _LXHealTarget.SetState(75); _LXAutoHeal.SetState(true); Drain(); Tick();
    Check(Test::health == 157 && Test::writes.size() == 1, "actual native path respects a 175 HP maximum and usable-bar target");

    Reset(); _LXAutoArmor.SetState(true); Drain(); Tick();
    Check(Test::writes.size() == 1 && Test::writes[0].armor && Test::armor == 100 && Test::health == 130,
        "actual auto armor refills armor without changing health");
    Test::armor = 0; Tick();
    Check(Test::writes.size() == 1, "actual armor cooldown blocks repeated refill attempts");
    _LXAutoArmor.SetState(false); Drain(); _LXAutoArmor.SetState(true); Drain(); Tick();
    Check(Test::writes.size() == 2 && Test::armor == 100,
        "completed armor disable and reenable reset the interrupted cooldown without an intermediate service tick");

    Reset(); Test::armor = 70; _LXAutoHeal.SetState(true); _LXHealArmor.SetState(true); Drain(); Tick();
    Check(Test::writes.size() == 2 && !Test::writes[0].armor && Test::writes[1].armor && Test::armor == 100,
        "instant heal linked armor refills above the armor trigger when explicitly enabled");
    Reset(); _LXAutoHeal.SetState(true); _LXHealArmor.SetState(true); _LXAutoArmor.SetState(true); Drain(); Tick();
    Check(Test::writes.size() == 2 && Test::writes[1].armor, "linked heal and auto armor share a single refill in the same tick");
    Reset(); _LXHealMode.SetState(1); _LXAutoHeal.SetState(true); _LXHealArmor.SetState(true); Drain(); Tick();
    Check(Test::writes.size() == 1 && !Test::writes[0].armor && Test::armor == 10,
        "progressive healing never uses the instant-heal armor option");

    bool allInvalidSkipped = true;
    for (int condition = 0; condition < 17; ++condition)
    {
        Reset();
        switch (condition)
        {
        case 0: Test::ped = 0; break;
        case 1: Test::exists = false; break;
        case 2: Test::isPed = false; break;
        case 3: Test::dead = true; break;
        case 4: Test::playerDead = true; break;
        case 5: Test::dying = true; break;
        case 6: Test::fatal = true; break;
        case 7: Test::model = 0; break;
        case 8: Test::validModel = false; break;
        case 9: Test::networked = true; Test::control = false; break;
        case 10: Test::transition = true; break;
        case 11: Test::switching = true; break;
        case 12: Test::health = 100; break;
        case 13: Test::maximumHealth = 100; break;
        case 14: Test::health = 201; break;
        case 15: Test::player = -1; break;
        case 16: Test::player = 32; break;
        }
        _LXAutoHeal.SetState(true); _LXAutoArmor.SetState(true); Drain(); Tick();
        allInvalidSkipped &= Test::writes.empty();
    }
    Check(allInvalidSkipped, "real native guards reject absent wrong dead dying fatal uncontrolled transitioning and inconsistent local contexts");

    Reset(); _LXAutoHeal.SetState(true); Drain(); Tick();
    Test::ped = 8; Test::model = 321; Test::health = 130; Tick();
    Check(Test::writes.size() == 2 && Test::writes.back().ped == 8, "actual ped and model change creates a fresh plan without writing to the previous ped");
    Test::transition = true; Tick(); Test::transition = false; Test::health = 130; Tick();
    Check(Test::writes.size() == 3, "interrupted actual context cancels old interval state before a new valid cycle");

    Reset(); Test::changeModelAt = 2; _LXAutoHeal.SetState(true); Drain(); Tick();
    Check(Test::writes.empty(), "fresh native revalidation cancels a model change between planning and dispatch");
    Reset(); Test::healExternallyAt = 2; _LXAutoHeal.SetState(true); _LXAutoArmor.SetState(true); Drain(); Tick();
    Check(Test::writes.empty(), "fresh native revalidation never reduces externally increased health or armor");

    Reset(); _LXAutoHeal.SetState(true); _LXAutoArmor.SetState(true); Drain(); g_Running = false;
    Tick();
    Check(Test::reads == 0 && Test::writes.empty(), "stopped runtime performs no survival native access");
}
