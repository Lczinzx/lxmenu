#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
#include "../../src/core/commands/Command.hpp"
#include "../../src/core/frontend/QuickAccess.hpp"

namespace YimMenu
{
    Command::Command(std::string name, std::string label, std::string description, int)
        : m_Name(name), m_Label(label), m_Description(description), m_Hash(Joaat(name)) {}
    void Command::Call() { OnCall(); }
    void Command::MarkDirty() {}
    IStateSerializer::IStateSerializer(const std::string& name) : m_SerComponentName(name), m_IsDirty(false) {}
}

#define LOG(level) std::cerr
#include "../../src/game/commands/PlayerCommand.cpp"

struct Recorder : YimMenu::PlayerCommand
{
    std::vector<int> ids;
    int batches = 0;
    Recorder() : PlayerCommand("lx_test_targets", "", "", 0, false) {}
    void OnCall(YimMenu::Player player) override { ids.push_back(player.GetId()); }
    void OnCall(const std::vector<YimMenu::Player>& players) override
    {
        ++batches;
        PlayerCommand::OnCall(players);
    }
};

void check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}

int main()
{
    using namespace YimMenu;
    Recorder recorder;
    PlayerAllCommand all("lx_test_targets", "", "", 0, &recorder);
    auto& players = Players::GetPlayers();

    all.Call();
    check(recorder.batches == 1 && recorder.ids.empty(), "actual all-player command accepts empty list without reserve underflow");

    players = {{1, {1, true}}};
    all.Call();
    check(recorder.batches == 2 && recorder.ids.empty(), "self-only session sends no player action");

    players.emplace(2, Player{2, true});
    all.Call();
    check(recorder.batches == 3 && recorder.ids == std::vector<int>{2}, "two-player session dispatches only the remote player");

    recorder.ids.clear();
    players.emplace(3, Player{3, false});
    all.Call();
    check(recorder.ids == std::vector<int>{2}, "invalid players remain excluded");

    recorder.ids.clear();
    Self::player.valid = false;
    all.Call();
    std::ranges::sort(recorder.ids);
    check(recorder.ids == std::vector<int>({1, 2}), "unavailable self preserves existing valid-player selection");
    check(QuickAccess::Get().Recent() == std::vector<std::string>{"lx_test_targets"}, "existing player command recent recording is preserved");
}
