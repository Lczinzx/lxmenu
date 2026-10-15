#pragma once
#include <functional>
#include <utility>
#include <vector>
namespace MatchmakingTest
{
	inline std::vector<std::function<void()>> jobs;
}
namespace YimMenu
{
	struct FiberPool
	{
		static void Push(std::function<void()> job) { MatchmakingTest::jobs.push_back(std::move(job)); }
	};
}
