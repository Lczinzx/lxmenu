#include "ListCommand.hpp"
#include "NumericState.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/frontend/Localization.hpp"

namespace YimMenu
{
	void ListCommand::OnCall()
	{
	}

	void ListCommand::SaveState(nlohmann::json& value)
	{
		value = m_State;
	}

	void ListCommand::LoadState(nlohmann::json& value)
	{
        if (!value.is_number_integer()) return;
        const auto state = ReadCommandInteger(value.get<double>(), std::nullopt, std::nullopt);
        if (state && (m_List.empty() || std::ranges::any_of(m_List, [&](const auto& item) { return item.first == *state; })))
            m_State = *state;
	}

	ListCommand::ListCommand(std::string name, std::string label, std::string description, std::vector<std::pair<int, const char*>> list, int def_val) :
	    Command(name, label, description, 0),
	    m_List(list),
	    m_State(def_val)
	{
		for (auto& [value, text] : m_List)
			text = Localization::Text(text);
	}

	int ListCommand::GetState()
	{
		return m_State;
	}

	void ListCommand::SetState(int state)
	{
        if (!m_List.empty() && !std::ranges::any_of(m_List, [&](const auto& item) { return item.first == state; })) return;
        m_State = state;
        FiberPool::Push(GuardCallback([this] {
            OnChange();
        }));
		MarkDirty();
	}

	void ListCommand::SetList(std::vector<std::pair<int, const char*>> list)
	{
		m_List = std::move(list);
		for (auto& [value, text] : m_List)
			text = Localization::Text(text);
        if (!m_List.empty() && !std::ranges::any_of(m_List, [&](const auto& item) { return item.first == m_State; }))
            m_State = m_List.front().first;
        MarkDirty();
    }

    std::vector<std::pair<int, const char*>>& ListCommand::GetList()
	{
		return m_List;
	}
}
