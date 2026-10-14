#pragma once
#include <cstdint>
#include <optional>

namespace YimMenu
{
	struct SessionSnapshot
	{
		bool active = false, started = false, transition = false, overlay = false, hosting = false;
		int players = 0, hostIndex = -1;
		bool compatiblePool = false, fastJoin = false, poolReady = false, fastJoinReady = false;
		bool operator==(const SessionSnapshot&) const = default;
	};

	struct SessionTraceEvent
	{
		SessionSnapshot snapshot;
		std::uint64_t sinceTraceMs = 0, observedSessionMs = 0;
		bool changed = false;
	};

	// Only observes samples. It does not identify a kick reason or alter a session.
	class SessionTrace
	{
		std::optional<SessionSnapshot> m_Last;
		std::uint64_t m_StartedAt = 0, m_SessionAt = 0, m_LastLogAt = 0;

	public:
		std::optional<SessionTraceEvent> Observe(const SessionSnapshot& sample, std::uint64_t nowMs)
		{
			const bool first = !m_Last;
			const bool online = sample.active && sample.started;
			if (first) m_StartedAt = nowMs;
			if (online && (first || !m_Last->active || !m_Last->started)) m_SessionAt = nowMs;
			const bool changed = first || sample != *m_Last;
			const bool periodic = !first && nowMs >= m_LastLogAt && nowMs - m_LastLogAt >= 60000;
			m_Last = sample;
			if (!changed && !periodic) return std::nullopt;
			m_LastLogAt = nowMs;
			return SessionTraceEvent{sample, nowMs >= m_StartedAt ? nowMs - m_StartedAt : 0,
			    online && nowMs >= m_SessionAt ? nowMs - m_SessionAt : 0, changed};
		}
	};
}
