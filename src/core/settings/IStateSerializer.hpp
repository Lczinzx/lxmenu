#pragma once
#include <atomic>
#include <cstdint>

namespace YimMenu
{
	class IStateSerializer
	{
		std::string m_SerComponentName;
		std::atomic<bool> m_IsDirty;
		std::atomic<std::uint64_t> m_Revision{0};

	public:
		IStateSerializer(const std::string& name);
		virtual void SaveStateImpl(nlohmann::json& state) = 0;
		virtual void LoadStateImpl(nlohmann::json& state) = 0;

		inline void SaveState(nlohmann::json& state)
		{
			const auto revision = m_Revision.load(std::memory_order_acquire);
			SaveStateImpl(state);
			m_IsDirty.store(false, std::memory_order_release);
			if (m_Revision.load(std::memory_order_acquire) != revision)
				m_IsDirty.store(true, std::memory_order_release);
		}

		inline void LoadState(nlohmann::json& state)
		{
			const auto revision = m_Revision.load(std::memory_order_acquire);
			LoadStateImpl(state);
			m_IsDirty.store(false, std::memory_order_release);
			if (m_Revision.load(std::memory_order_acquire) != revision)
				m_IsDirty.store(true, std::memory_order_release);
		}

		virtual bool IsStateDirty()
		{
			return m_IsDirty.load(std::memory_order_acquire);
		}

		inline void MarkStateDirty()
		{
			m_Revision.fetch_add(1, std::memory_order_acq_rel);
			m_IsDirty.store(true, std::memory_order_release);
		}

		inline const std::string& GetSerializerComponentName()
		{
			return m_SerComponentName;
		}
	};
}
