#pragma once
#include <chrono>
#include <unordered_set>
#include <atomic>

namespace YimMenu
{
	class PlayerData
	{
	public:
		std::atomic<bool> m_IsModder{false};
		std::atomic<bool> m_RunFreemodeStateKick{false};
	};
}
