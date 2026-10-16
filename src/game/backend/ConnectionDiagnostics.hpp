#pragma once
#include <array>
#include <atomic>
#include <cstdint>

namespace YimMenu
{
	struct ConnectionObservations
	{
		std::uint64_t errors = 0, closed = 0, bandwidth = 0, outOfMemory = 0, kickMessages = 0;
		bool operator==(const ConnectionObservations&) const = default;
	};

	// Transport callbacks only increment fixed counters. No allocation, logging,
	// native call, peer identity or packet body access on the network thread.
	class ConnectionDiagnostics
	{
		std::array<std::atomic<std::uint64_t>, 5> m_Counts{};
	public:
		void ObserveTransport(int type) noexcept
		{
			switch (type)
			{
			case 2: m_Counts[0].fetch_add(1, std::memory_order_relaxed); break;
			case 3: m_Counts[1].fetch_add(1, std::memory_order_relaxed); break;
			case 6: m_Counts[2].fetch_add(1, std::memory_order_relaxed); break;
			case 7: m_Counts[3].fetch_add(1, std::memory_order_relaxed); break;
			default: break;
			}
		}
		void ObserveKickMessage() noexcept { m_Counts[4].fetch_add(1, std::memory_order_relaxed); }
		ConnectionObservations Read() const noexcept
		{
			return {m_Counts[0].load(std::memory_order_relaxed), m_Counts[1].load(std::memory_order_relaxed),
			    m_Counts[2].load(std::memory_order_relaxed), m_Counts[3].load(std::memory_order_relaxed),
			    m_Counts[4].load(std::memory_order_relaxed)};
		}
	};
	inline ConnectionDiagnostics g_ConnectionDiagnostics;
}
