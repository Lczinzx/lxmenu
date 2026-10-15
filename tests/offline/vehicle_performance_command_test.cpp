#include <atomic>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include "../../src/core/commands/Command.hpp"
#include "../../src/core/commands/Commands.hpp"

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
#include "../../src/core/commands/BoolCommand.cpp"
#include "../../src/core/commands/LoopedCommand.cpp"
#include "../../src/core/commands/IntCommand.cpp"
#include "../../src/game/features/vehicle/VehiclePerformance.cpp"

using namespace YimMenu;
using namespace YimMenu::Features;
namespace Test = YimMenu::VehiclePerformanceTest;
void Check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}
void Drain() { while (!FiberPool::jobs.empty()) FiberPool::RunNext(); }
void Frame() { Test::BeginFrame(); _LXVehicleTorque.Tick(); }
void Reset()
{
    g_Running = true;
    _LXVehicleTorque.SetState(false); Drain();
    _LXVehicleTorquePercent.SetState(150); _LXVehicleTorqueAcceleratorOnly.SetState(true); Drain();
    Test::Reset();
}
void Enable() { _LXVehicleTorque.SetState(true); Drain(); }
int main()
{
    Check(Test::reads == 0 && Test::writes.empty(), "registering real vehicle controls never touches GTA natives");
    Check(!_LXVehicleTorque.GetState() && _LXVehicleTorquePercent.GetState() == 100,
        "torque feature starts disabled with a neutral value");
    Check(Commands::GetCommand("lxvehicletorque"_J) == &_LXVehicleTorque
        && Commands::GetCommand("lxvehicletorquepercent"_J) == &_LXVehicleTorquePercent
        && Commands::GetCommand("lxvehicletorqueacceleratoronly"_J) == &_LXVehicleTorqueAcceleratorOnly,
        "new controls register stable unique IDs for search favorites and profiles");
    Frame();
    Check(Test::reads == 0 && Test::writes.empty(), "disabled ticks do not read or write vehicle natives");
    Reset(); _LXVehicleTorque.SetState(true); Frame();
    Check(Test::reads == 0 && Test::writes.empty(), "pending enable waits for the script fiber callback");
    Drain(); Frame();
    Check(Test::writes.size() == 1 && Test::writes[0].vehicle == 10 && Test::writes[0].multiplier == 1.5f,
        "real adapter applies bounded torque only to the local controlled driver vehicle");
    Frame();
    Check(Test::writes.size() == 2 && Test::frameMultiplier == 1.5f, "active adapter reapplies the documented effect on each eligible frame");
    const int readsBeforeDisable = Test::reads;
    _LXVehicleTorque.SetState(false); Drain(); Frame();
    Check(Test::writes.size() == 2 && Test::reads == readsBeforeDisable && Test::frameMultiplier == 1.0f,
        "disable stops frame calls without a guessed reset write on the previous vehicle");
    Enable(); _LXVehicleTorquePercent.SetState(100); Drain();
    const int neutralReads = Test::reads; Frame();
    Check(Test::writes.size() == 2 && Test::reads == neutralReads && Test::frameMultiplier == 1.0f,
        "neutral selection stops overrides without modifying persistent vehicle state");

    Reset(); Test::accelerator = false; Enable(); Frame();
    Check(Test::writes.empty(), "accelerator-only option skips a coasting frame");
    _LXVehicleTorqueAcceleratorOnly.SetState(false); Drain(); Frame();
    Check(Test::writes.size() == 1, "unrestricted option is implemented and still uses the local guarded vehicle");
    _LXVehicleTorquePercent.SetState(-999); Drain(); Frame();
    Check(std::abs(Test::writes.back().multiplier - 0.2f) < 0.00001f, "real numeric command clamps low user input to positive twenty percent");
    _LXVehicleTorquePercent.SetState(999); Drain(); Frame();
    Check(std::abs(Test::writes.back().multiplier - 1.8f) < 0.00001f, "real numeric command clamps high user input to one hundred eighty percent");

    bool allInvalidSkipped = true;
    for (int scenario = 0; scenario < 21; ++scenario)
    {
        Reset();
        switch (scenario)
        {
        case 0: Test::ped = 0; break;
        case 1: Test::pedExists = false; break;
        case 2: Test::vehicle = 0; break;
        case 3: Test::vehicleExists = false; break;
        case 4: Test::pedType = false; break;
        case 5: Test::vehicleType = false; break;
        case 6: Test::pedDead = true; break;
        case 7: Test::vehicleDead = true; break;
        case 8: Test::dying = true; break;
        case 9: Test::sitting = false; break;
        case 10: Test::entering = true; break;
        case 11: Test::exiting = true; break;
        case 12: Test::pedModel = 0; break;
        case 13: Test::vehicleModel = 0; break;
        case 14: Test::validPedModel = false; break;
        case 15: Test::validVehicleModel = false; break;
        case 16: Test::pedNetworked = true; Test::pedControl = false; break;
        case 17: Test::vehicleNetworked = true; Test::vehicleControl = false; break;
        case 18: Test::driver = false; break;
        case 19: Test::car = false; break;
        case 20: Test::engine = false; break;
        }
        Enable(); Frame(); allInvalidSkipped &= Test::writes.empty();
    }
    Check(allInvalidSkipped, "twenty one invalid ped vehicle model ownership driver and engine contexts never mutate the game");
    Reset(); Test::car = false; Test::bike = true; Enable(); Frame();
    Check(Test::writes.size() == 1, "road motorcycle model is supported");
    Reset(); Test::car = false; Test::quad = true; Enable(); Frame();
    Check(Test::writes.size() == 1, "quad model is supported without enabling aircraft boat or train models");

    Reset(); Enable(); Frame(); Test::transition = true; Frame();
    Check(Test::writes.size() == 1 && Test::frameMultiplier == 1.0f, "transition ends the current frame effect without writing to the old vehicle");
    Reset(); Test::switching = true; Enable(); Frame();
    Check(Test::writes.empty(), "player switch prevents torque dispatch");
    Reset(); Enable(); Frame(); Test::driver = false; Frame();
    Check(Test::writes.size() == 1 && Test::frameMultiplier == 1.0f, "leaving the driver seat naturally stops the per-frame override");
    Reset(); Enable(); Frame(); Test::vehicle = 11; Frame();
    Check(Test::writes.size() == 2 && Test::writes[0].vehicle == 10 && Test::writes[1].vehicle == 11,
        "successive frames use the fresh vehicle without restoring or retargeting the old one");

    Reset(); Test::changePedAt = 2; Enable(); Frame();
    Check(Test::writes.empty(), "live ped change between planning and dispatch cancels the request");
    Reset(); Test::changeVehicleAt = 2; Enable(); Frame();
    Check(Test::writes.empty(), "live vehicle change between planning and dispatch cancels the request");
    Reset(); Test::changeModelAt = 2; Enable(); Frame();
    Check(Test::writes.empty(), "live vehicle model change between planning and dispatch cancels the request");
    Reset(); Enable(); g_Running = false; Frame();
    Check(Test::reads == 0 && Test::writes.empty(), "stopped runtime never touches vehicle natives");
    Check(Test::persistentWrites == 0 && Test::lifetimePersistentWrites == 0, "adapter never uses persistent max speed or transmission setters");
}
