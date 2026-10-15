#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include "../../src/game/backend/Players.cpp"
namespace YimMenu
{
	void SamplePlayerInfo(PlayerInfoSnapshot& info)
	{
		PlayersTest::Native();
		if (auto callback = std::exchange(PlayersTest::duringSample, {})) callback();
		info.health = 99;
	}
}
void check(bool ok, const char* label) { if (!ok) throw std::runtime_error(label); std::cout << "PASS " << label << '\n'; }
int main() try
{
	using namespace YimMenu;
	using namespace PlayersTest;
	Players::Shutdown();
	check(!std::is_reference_v<decltype(Players::GetPlayers())>, "registry returns an owned container rather than a mutable map reference");
	check(Players::GetPlayers().empty() && Players::GetInfoSnapshot()->empty(), "shutdown exposes an empty registry and immutable display snapshot");
	CNetGamePlayer a, b, replacement;
	Init(a, 2, 12); Init(b, 3, 13); a.local = true;
	onSavedJoin = [] { (void)Players::GetPlayers(); };
	Players::OnPlayerJoin(&a); Players::OnPlayerJoin(&b); onSavedJoin = {};
	check(Players::GetSelected().GetHandle() == &a, "local player selection is restored without render-time game reads");
	check(Players::GetInfoSnapshot()->size() == 2 && (*Players::GetInfoSnapshot())[0].identity.slot == 2,
	    "same-name players both survive sorting with a slot tie-breaker");
	check(Players::GetByRID(12).GetHandle() == &a && Players::GetByHostToken(1013).GetHandle() == &b && Players::GetByMessageId(2012).GetHandle() == &a,
	    "RID host-token and message lookups use owned metadata");
	Players::SetSelected(std::uint8_t{2}); const auto identity = Players::GetSelectedIdentity();
	Players::SetSelected(std::uint8_t{3});
	check(Players::Resolve(identity).GetHandle() == &a, "a captured click identity remains its original target after selection changes");
	auto altered = identity; ++altered.rid;
	check(!Players::Resolve(altered).GetHandle(), "RID mismatch rejects an otherwise identical click token");
	altered = identity; altered.slot = 3;
	check(!Players::Resolve(altered).GetHandle(), "slot mismatch rejects a click token");
	auto retained = Players::GetInfoSnapshot();
	auto data = Players::GetPlayerData(&a); data->m_IsModder = true;
	Players::RequestInfoRefresh(); Players::RequestInfoRefresh();
	check(jobs.size() == 1 && nativeCalls == 0, "render refresh requests coalesce without invoking natives");
	Drain();
	check(Players::GetInfoSnapshot()->at(0).health == 99 && Players::GetInfoSnapshot()->at(0).modder,
	    "script job publishes sampled display values and atomic menu flags");
	Players::OnPlayerLeave(&a);
	check(!Players::Resolve(identity).GetHandle() && Players::GetInfoSnapshot()->size() == 1,
	    "leave immediately invalidates tokens and removes current displayed membership");
	check(retained->size() == 2 && retained->at(0).name == "Same" && data->m_IsModder,
	    "retained display snapshot and shared menu data survive leave");
	Init(replacement, 2, 12); Players::OnPlayerJoin(&replacement);
	check(!Players::Resolve(identity).GetHandle(), "reused slot and same RID cannot revive a prior player generation");
	Players::OnPlayerLeave(&a);
	check(Players::GetByRID(12).GetHandle() == &replacement, "late leave for a replaced handle cannot erase the new occupant");
	Players::SetSelected(std::uint8_t{2}); auto beforeShutdown = Players::GetSelectedIdentity();
	Players::RequestInfoRefresh(); duringSample = [] { Players::Shutdown(); };
	Drain();
	check(Players::GetInfoSnapshot()->empty() && !Players::GetSelected().GetHandle(), "shutdown during sampling cannot publish an old snapshot or selection");
	check(data->m_IsModder.load(), "shared menu flags survive shutdown while their caller retains ownership");
	Players::OnPlayerJoin(&replacement); Players::SetSelected(std::uint8_t{2});
	check(Players::GetSelectedIdentity().epoch != beforeShutdown.epoch && !Players::Resolve(beforeShutdown).GetHandle(),
	    "new session epoch rejects tokens even when slot RID and engine pointer repeat");
	Players::OnPlayerLeave(&replacement); Players::OnPlayerJoin(&replacement);
	failEnqueue = true; Players::RequestInfoRefresh(); failEnqueue = false; Players::RequestInfoRefresh();
	check(jobs.size() == 1, "enqueue failure releases refresh state for a later retry"); Drain();
	Players::OnPlayerLeave(&replacement); Players::OnPlayerJoin(&replacement);
	duringSample = [&] { Players::OnPlayerLeave(&replacement); };
	Players::RequestInfoRefresh(); Drain();
	check(Players::GetInfoSnapshot()->empty(), "leave during sampling filters the removed generation before publish");
	Players::Shutdown();
	auto heapPlayer = std::make_unique<CNetGamePlayer>(); Init(*heapPlayer, 4, 14); heapPlayer->name = "Owned";
	Players::OnPlayerJoin(heapPlayer.get()); auto heapSnapshot = Players::GetInfoSnapshot();
	Players::OnPlayerLeave(heapPlayer.get()); heapPlayer.reset();
	check(heapSnapshot->size() == 1 && heapSnapshot->at(0).name == "Owned" && heapSnapshot->at(0).identity.rid == 14,
	    "display values remain readable after the underlying player allocation is destroyed");
	std::atomic<bool> finished = false, readerOkay = true;
	std::thread reader([&] {
		while (!finished)
		{
			auto snapshot = Players::GetInfoSnapshot(); auto players = Players::GetPlayers();
			for (const auto& item : *snapshot) if (item.name != "Same") readerOkay = false;
			(void)Players::GetSelectedIdentity(); (void)Players::GetByRID(12);
			for (const auto& [slot, player] : players) if (slot >= 32 || !player.GetHandle()) readerOkay = false;
		}
	});
	for (int i = 0; i < 2000; ++i)
	{
		Players::OnPlayerJoin(&replacement); Players::SetSelected(std::uint8_t{2});
		if (i % 2) Players::Shutdown(); else Players::OnPlayerLeave(&replacement);
	}
	finished = true; reader.join();
	check(readerOkay, "concurrent snapshot lookup and iteration survive repeated join leave and shutdown");
	Players::Shutdown(); Players::OnPlayerJoin(&replacement); Players::SetSelected(std::uint8_t{2});
	const auto beforeMetadataChange = Players::GetSelectedIdentity();
	replacement.m_MessageId = 9000; replacement.gamer.m_HostToken = 7000; replacement.gamer.m_GamerHandle.m_RockstarId = 99;
	check(Players::GetByMessageId(9000).GetHandle() == &replacement && !Players::GetByMessageId(2012).GetHandle(),
	    "message-ID lookup follows current connection metadata without another join event");
	check(Players::GetByHostToken(7000).GetHandle() == &replacement && !Players::GetByHostToken(1012).GetHandle()
	    && Players::GetByRID(99).GetHandle() == &replacement && !Players::GetByRID(12).GetHandle(),
	    "host-token and RID lookups preserve current-field behavior");
	check(!Players::Resolve(beforeMetadataChange).GetHandle(), "changed live RID immediately invalidates an earlier click identity");
	Players::RequestInfoRefresh(); Drain();
	check(Players::GetInfoSnapshot()->at(0).identity.rid == 99
	    && Players::GetInfoSnapshot()->at(0).identity.generation != beforeMetadataChange.generation,
	    "refresh publishes a new identity generation when live RID changes");
	replacement.gamerAvailable = false;
	check(!Players::GetByRID(99).GetHandle() && !Players::GetByHostToken(7000).GetHandle(),
	    "unavailable gamer metadata is skipped without dereferencing null");
	replacement.gamerAvailable = true;
	auto emptyOne = Players::GetPlayerData(nullptr); emptyOne->m_IsModder = true;
	const auto emptyTwo = Players::GetPlayerData(nullptr);
	check(emptyOne != emptyTwo && !emptyTwo->m_IsModder, "unknown player data cannot leak flags into another unknown entry");
	Players::SetSelected(std::uint8_t{2}); const auto oldSlotIdentity = Players::GetSelectedIdentity();
	replacement.m_PlayerIndex = 5;
	check(!Players::Resolve(oldSlotIdentity).GetHandle(), "live index migration rejects the previous slot token before the join callback");
	Players::OnPlayerJoin(&replacement);
	check(Players::GetPlayers().size() == 1 && Players::GetPlayers().contains(5) && !Players::GetPlayers().contains(2)
	    && Players::GetInfoSnapshot()->size() == 1 && Players::GetInfoSnapshot()->at(0).identity.slot == 5,
	    "reassigning the same engine player moves its registry and display entry without a duplicate alias");
	check(!Players::Resolve(oldSlotIdentity).GetHandle(), "index reassignment cannot revive a click from the old generation");
	Players::SetSelected(std::uint8_t{5}); replacement.physical = false;
	check(!Players::Resolve(Players::GetSelectedIdentity()).GetHandle(), "nonphysical player is rejected before a queued action dispatches");
	replacement.physical = true;
	lua_State state; a.name = "Changed after leave";
	for (auto& callback : luaCallbacks) callback(&state);
	check(!luaStrings.empty() && std::ranges::all_of(luaStrings, [](const auto& name) { return name == "Same" || name == "Owned"; }),
	    "deferred Lua callbacks use owned join and leave values after engine metadata changes");
}
catch (const std::exception& error) { std::cerr << "FAIL " << error.what() << '\n'; return 1; }
