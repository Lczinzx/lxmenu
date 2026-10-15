#pragma once
#include "PlayersTest.hpp"
namespace YimMenu
{
	struct FiberPool
	{
		static void Push(std::function<void()> callback)
		{
			std::lock_guard lock(PlayersTest::jobsMutex);
			if (PlayersTest::failEnqueue) throw std::runtime_error("queue unavailable");
			PlayersTest::jobs.push_back(std::move(callback));
		}
	};
}
