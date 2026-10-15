#include <cstdint>
#include <cstring>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#define LOGF(...) ((void)0)
#ifndef MATCHMAKING_SOURCE
#define MATCHMAKING_SOURCE "../../src/game/backend/CustomMatchmaking.cpp"
#endif
#include MATCHMAKING_SOURCE

namespace MatchmakingTest
{
	struct Input { std::uint64_t session; unsigned players; std::string id; };
	inline std::vector<Input> advertised, updated;
	inline std::vector<std::string> removed;
	inline std::string primaryId = "host";
	inline MatchmakingId* primaryOutput = nullptr;
	inline int nextId = 0;
	inline bool failNext = false;
	inline bool pendingNext = false;
	inline rage::rlTaskStatus* pendingStatus = nullptr;
	inline std::function<void()> whenPending;
	void RunOne()
	{
		if (jobs.empty()) throw std::runtime_error("missing queued job");
		auto job = std::move(jobs.back());
		jobs.pop_back();
		job();
	}
	void Drain() { while (!jobs.empty()) RunOne(); }
	MatchmakingId Id(const std::string& text)
	{
		MatchmakingId id{};
		std::memcpy(id.m_data1, text.c_str(), text.size() + 1);
		return id;
	}
}
namespace YimMenu::Hooks
{
	bool Matchmaking::MatchmakingAdvertise(int, int, int, MatchmakingAttributes* attrs, std::uint64_t, rage::rlSessionInfo* info, MatchmakingId* id, rage::rlTaskStatus* status)
	{
		using namespace MatchmakingTest;
		auto label = id == primaryOutput ? primaryId : "extra" + std::to_string(++nextId);
		*id = Id(label);
		advertised.push_back({info->m_SessionId, attrs->m_ParamValues[2], label});
		if (std::exchange(failNext, false)) { status->m_Status = 2; status->m_ErrorCode = 71; return false; }
		if (std::exchange(pendingNext, false))
		{
			status->m_Status = 1;
			pendingStatus = status;
			onYield = [] {
				if (auto callback = std::exchange(whenPending, {})) callback();
				pendingStatus->m_Status = 3;
			};
		}
		else status->m_Status = 3;
		return true;
	}
	bool Matchmaking::MatchmakingUpdate(int, MatchmakingId* id, int, int, rage::rlSessionInfo* info, MatchmakingAttributes* attrs, rage::rlTaskStatus*)
	{
		MatchmakingTest::updated.push_back({info->m_SessionId, attrs->m_ParamValues[2], id->m_data1});
		return true;
	}
	bool Matchmaking::MatchmakingUnadvertise(int, MatchmakingId* id, rage::rlTaskStatus*)
	{
		MatchmakingTest::removed.emplace_back(id->m_data1);
		return true;
	}
}

void check(bool ok, const char* label)
{
	if (!ok) throw std::runtime_error(label);
	std::cout << "PASS " << label << '\n';
}
void RunScenario(const std::string& mode)
{
	using namespace YimMenu;
	using namespace MatchmakingTest;
	advertised.clear(); updated.clear(); removed.clear();
	primaryId = "host-" + mode;
	int slots = 32, available = 30;
	rage::rlSessionInfo info{};
	info.m_SessionId = 10;
	MatchmakingAttributes attrs{};
	attrs.m_ParamValues[2] = 5;
	MatchmakingId host{};
	primaryOutput = &host;
	rage::rlTaskStatus status{};
	if (mode == "all")
	{
		check(CustomMatchmaking::OnAdvertise(slots, available, &info, &attrs, &host, &status) && jobs.empty(), "disabled multiplex preserves original advertise path");
		Features::_MultiplexSession.SetState(true);
		Features::_MultiplexCount.SetState(3);
		status.m_Status = 1;
		check(!CustomMatchmaking::OnAdvertise(slots, available, &info, &attrs, &host, &status) && jobs.empty(), "in-progress task is not enqueued twice");
		status.m_Status = 0;
		failNext = true;
		CustomMatchmaking::OnAdvertise(slots, available, &info, &attrs, &host, &status);
		RunOne();
		check(status.m_Status == 2 && jobs.empty(), "failed primary advertise keeps failure and creates no extra jobs");
		advertised.clear();
	}
	Features::_MultiplexSession.SetState(true);
	Features::_MultiplexCount.SetState(3);
	status = {};
	check(!CustomMatchmaking::OnAdvertise(slots, available, &info, &attrs, &host, &status) && status.m_Status == 1, "multiplex primary begins asynchronously");
	RunOne();
	check(status.m_Status == 3 && jobs.size() == 2, "primary success timing and selected additional count are preserved");
	if (mode == "queued-cancel")
	{
		check(CustomMatchmaking::OnUnadvertise(&host), "main session unadvertise still falls through to game");
		Drain();
		check(advertised.size() == 1, "queued additional advertise never starts after its host retires");
		return;
	}
	if (mode == "late-result")
	{
		pendingNext = true;
		whenPending = [&] { CustomMatchmaking::OnUnadvertise(&host); };
		RunOne();
		check(removed.size() == 1 && removed.front() == advertised.back().id, "in-flight additional result is cleaned when host retires while waiting");
		Drain();
		check(advertised.size() == 2, "remaining queued task cannot recreate retired advertisement");
		return;
	}
	if (mode == "late-replace")
	{
		pendingNext = true;
		whenPending = [&] {
			CustomMatchmaking::OnUnadvertise(&host);
			status = {};
			CustomMatchmaking::OnAdvertise(slots, available, &info, &attrs, &host, &status);
			RunOne();
		};
		RunOne();
		check(removed.size() == 1 && removed.front() == advertised[1].id, "old in-flight result cannot attach to a re-advertised primary");
		Drain();
		check(advertised.size() == 5, "only new generation starts its two pending additional jobs");
		CustomMatchmaking::OnUnadvertise(&host);
		Drain();
		check(removed.size() == 3, "replacing a primary cleans old late result and new completed extras exactly once");
		return;
	}
	if (mode == "all") { info.m_SessionId = 90; attrs.m_ParamValues[2] = 29; }
	Drain();
	check(advertised.size() == 3 && advertised[1].session == 10 && advertised[1].players == 5 && advertised[2].session == 10 && advertised[2].players == 5, "additional advertisements own input snapshots after primary success");
	const auto extra = Id(advertised.back().id);
	auto extraCopy = extra;
	check(!CustomMatchmaking::OnUnadvertise(&extraCopy), "active extra advertisements retain existing automatic removal protection");
	info.m_SessionId = 40;
	attrs.m_ParamValues[2] = 8;
	CustomMatchmaking::OnUpdate(slots, available, &info, &attrs, &host);
	if (mode == "all" || mode == "update-snapshot") { info.m_SessionId = 41; attrs.m_ParamValues[2] = 9; }
	if (mode == "update-cancel")
	{
		CustomMatchmaking::OnUnadvertise(&host);
		Drain();
		check(updated.empty(), "queued updates cannot run after host retires");
		return;
	}
	Drain();
	check(updated.size() == 2 && updated[0].session == 40 && updated[0].players == 8 && updated[1].session == 40 && updated[1].players == 8, "queued updates own session and attributes snapshots");
	check(CustomMatchmaking::OnUnadvertise(&host), "primary removal preserves original fallback");
	Drain();
	check(removed.size() == 2, "primary removal releases each completed additional advertisement once");
	check(CustomMatchmaking::OnUnadvertise(&extraCopy), "retired extras are no longer blocked by stale map entries");
	CustomMatchmaking::OnUnadvertise(&host);
	Drain();
	check(removed.size() == 2, "repeated primary removal cannot replay retired cleanup");
	advertised.clear();
	status = {};
	CustomMatchmaking::OnAdvertise(slots, available, &info, &attrs, &host, &status);
	RunOne();
	Drain();
	CustomMatchmaking::OnUnadvertise(&host);
	Drain();
	check(removed.size() == 4, "re-advertising a retired primary creates an independent generation");
	check(CustomMatchmaking::OnUnadvertise(&extraCopy), "old extra cannot become protected by a new generation");
}

int main(int argc, char** argv) try
{
	if (argc > 1) RunScenario(argv[1]);
	else
		for (const char* mode : {"all", "queued-cancel", "late-result", "update-cancel", "late-replace", "stale-map"})
			RunScenario(mode);
}
catch (const std::exception& error)
{
	std::cerr << "FAIL " << error.what() << '\n';
	return 1;
}
