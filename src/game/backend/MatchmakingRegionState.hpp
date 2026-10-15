#pragma once
#include <array>
#include <optional>

namespace YimMenu
{
	// Used on the script thread. Owners keep their existing per-tick writes;
	// the original region belongs to the whole override lifetime, not one option.
	class MatchmakingRegionState
	{
	public:
		enum class Owner { CompatiblePool, SelectedRegion };

	private:
		std::optional<int> m_Original;
		std::array<bool, 2> m_Active{};
		std::array<std::optional<int>, 2> m_Values{};

	public:
		void Begin(Owner owner, int region)
		{
			const auto index = static_cast<unsigned>(owner);
			if (m_Active[index]) return;
			if (!m_Original) m_Original = region;
			m_Active[index] = true;
			m_Values[index].reset();
		}

		void Write(Owner owner, int value, int& region)
		{
			const auto index = static_cast<unsigned>(owner);
			if (!m_Active[index]) return;
			m_Values[index] = value;
			region = value;
		}

		void End(Owner owner, int& region)
		{
			const auto index = static_cast<unsigned>(owner);
			if (!m_Active[index]) return;
			m_Active[index] = false;
			m_Values[index].reset();
			const auto other = 1u - index;
			region = m_Values[other].value_or(*m_Original);
			if (!m_Active[other]) m_Original.reset();
		}
	};

	inline MatchmakingRegionState g_MatchmakingRegionState;
}
