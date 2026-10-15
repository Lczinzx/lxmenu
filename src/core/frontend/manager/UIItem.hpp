#pragma once
#include "core/util/Joaat.hpp"

namespace YimMenu
{
	// Preferably, all items should be saved in a global instance to make UI elements searchable
	class UIItem
	{
	protected:
		std::string m_SearchLabel;
		std::optional<std::uint32_t> m_SearchCommand;

	public:
		virtual void Draw() = 0;
        const std::string& SearchLabel() const { return m_SearchLabel; }
        std::optional<std::uint32_t> SearchCommand() const { return m_SearchCommand; }
        virtual std::vector<std::shared_ptr<UIItem>> SearchChildren() const { return {}; }
		virtual bool CanDraw()
		{
			return true;
		}
	};
}