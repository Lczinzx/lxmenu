#pragma once
#include <functional>
#include <mutex>
#include <queue>
#include <utility>

namespace YimMenu
{
	// The caller starts one worker only when Push returns true. Drain may yield in
	// a callback; subsequent jobs still wait for that callback to finish.
	class OrderedCallbacks
	{
		std::mutex m_Mutex;
		std::queue<std::function<void()>> m_Jobs;
		bool m_Active = false;

	public:
		bool Push(std::function<void()> job)
		{
			std::lock_guard lock(m_Mutex);
			m_Jobs.push(std::move(job));
			return !std::exchange(m_Active, true);
		}

		void Drain()
		{
			try
			{
				while (true)
				{
					std::function<void()> job;
					{
						std::lock_guard lock(m_Mutex);
						if (m_Jobs.empty()) { m_Active = false; return; }
						job = std::move(m_Jobs.front());
						m_Jobs.pop();
					}
					job();
				}
			}
			catch (...)
			{
				// Do not apply stale edits after an action fails unexpectedly.
				std::lock_guard lock(m_Mutex);
				m_Jobs = {};
				m_Active = false;
				throw;
			}
		}
	};
}
