#include <algorithm>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include "../../src/game/backend/Players.cpp"
#include "../../src/game/backend/PlayerInfoSnapshot.cpp"
#include "../../src/game/frontend/items/PlayerCommandItem.cpp"
#ifndef PLAYER_INFO_SOURCE
#define PLAYER_INFO_SOURCE "../../src/game/frontend/submenus/Player/Info.cpp"
#endif
#include PLAYER_INFO_SOURCE
#ifndef PLAYER_INFO_BASELINE
#include "../../src/game/frontend/submenus/Players.cpp"
namespace YimMenu::Submenus
{
	std::shared_ptr<Category> BuildTrollMenu() { return std::make_shared<Category>("Troll"); }
	std::shared_ptr<Category> BuildToxicMenu() { return std::make_shared<Category>("Toxic"); }
	std::shared_ptr<Category> BuildKickMenu() { return std::make_shared<Category>("Kick"); }
}
#endif
void check(bool ok, const char* label) { if (!ok) throw std::runtime_error(label); std::cout << "PASS " << label << '\n'; }
int main(int argc, char** argv) try
{
	using namespace YimMenu; using namespace PlayersTest;
	const bool targetBaseline = argc > 1 && std::string(argv[1]) == "target";
	CNetGamePlayer a, b, replacement; Init(a,2,12); Init(b,3,13); a.local=true;
	Players::OnPlayerJoin(&a); Players::OnPlayerJoin(&b);
	Players::RequestInfoRefresh(); Drain();
	check(nativeCalls > 0 && Players::GetInfoSnapshot()->at(0).health == 100 && Players::GetInfoSnapshot()->at(0).rank == 7,
	    "actual sampler gathers native and global data only from the script worker");
	auto menu = Submenus::BuildInfoMenu();
	Players::SetSelected(std::uint8_t{2}); nativeCalls=0; rawReads=0;
	if (targetBaseline) script=true;
	ImGui::click="Ver perfil do Social Club"; menu->Draw();
	if (targetBaseline) script=false;
	if (!targetBaseline) check(nativeCalls == 0 && rawReads == 0, "actual player info drawing invokes no game natives or raw player getters");
	Players::SetSelected(std::uint8_t{3}); Drain();
	check(profileSlots.size() == 1 && profileSlots.front() == 2, "profile click keeps its original player when selection changes before the job");
	Players::SetSelected(std::uint8_t{2}); ImGui::click="Adicionar amigo"; menu->Draw(); Players::SetSelected(std::uint8_t{3}); Drain();
	check(friendSlots.size() == 1 && friendSlots.front() == 2, "friend click keeps its captured player rather than the later selection");
	Players::SetSelected(std::uint8_t{2}); ImGui::click="Adicionar aos salvos"; menu->Draw(); Players::SetSelected(std::uint8_t{3}); Drain();
	check(savedIds.size() == 1 && savedIds.front() == 12, "save-player click captures its RID and runs away from rendering");
	Players::SetSelected(std::uint8_t{2}); ImGui::click="Ver perfil do Social Club"; menu->Draw(); Players::OnPlayerLeave(&a);
	Init(replacement,2,12); Players::OnPlayerJoin(&replacement); Drain();
	check(profileSlots.size() == 1, "queued profile action rejects a replacement with the same slot and RID");
	Players::SetSelected(std::uint8_t{2}); ImGui::click="Adicionar amigo"; menu->Draw(); Players::Shutdown(); Players::OnPlayerJoin(&replacement); Drain();
	check(friendSlots.size() == 1, "queued friend action rejects a new session epoch");
#ifndef PLAYER_INFO_BASELINE
	Players::OnPlayerJoin(&b); nativeCalls=0; rawReads=0;
	ImGui::selectableNames.clear(); ImGui::selectableIds.clear(); Submenus::DrawPlayerList(false);
	check(nativeCalls == 0 && rawReads == 0 && ImGui::selectableNames.size() == 2,
	    "actual compact roster keeps both duplicate names without native or raw-player reads");
	check(ImGui::selectableIds[0] != ImGui::selectableIds[1], "compact same-name selections use distinct slot-scoped widget IDs");
	ImGui::selectableNames.clear(); Submenus::DrawPlayerList(true);
	check(ImGui::selectableNames.size() == 2 && nativeCalls == 0 && rawReads == 0,
	    "actual external roster also consumes owned display snapshots");
	PlayerCommand command; Commands::command<PlayerCommand> = &command;
	PlayerCommandItem item("test"_J); Players::SetSelected(std::uint8_t{2}); ImGui::click="Test command"; item.Draw(); Players::SetSelected(std::uint8_t{3}); Drain();
	check(command.targets.size() == 1 && command.targets.front() == &replacement, "actual player-command item captures the click identity");
	Players::SetSelected(std::uint8_t{2}); ImGui::click="Test command"; item.Draw(); Players::Shutdown(); Players::OnPlayerJoin(&replacement); Drain();
	check(command.targets.size() == 1, "actual player-command item rejects its old session token");
#endif
}
catch (const std::exception& error) { std::cerr << "FAIL " << error.what() << '\n'; return 1; }
