#pragma once
#include <functional>
#include <utility>
namespace MatchmakingTest
{
	inline std::function<void()> onYield;
}
namespace YimMenu
{
	struct ScriptMgr
	{
		static void Yield()
		{
			if (auto callback = std::exchange(MatchmakingTest::onYield, {})) callback();
			else throw std::runtime_error("unexpected asynchronous wait");
		}
	};
}
