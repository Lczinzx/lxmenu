#include "ListCommand.hpp"
#include "NumericState.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/frontend/Localization.hpp"

namespace
{
	std::vector<std::pair<int, std::string>> TranslateList(std::vector<std::pair<int, const char*>> list)
	{
		std::vector<std::pair<int, std::string>> translated;
		translated.reserve(list.size());
		for (const auto& [value, text] : list)
			translated.emplace_back(value, YimMenu::Localization::Text(text ? text : ""));
		return translated;
	}
}

namespace YimMenu
{
	void ListCommand::OnCall()
	{
	}

	void ListCommand::SaveState(nlohmann::json& value)
	{
		value = GetState();
	}

	void ListCommand::LoadState(nlohmann::json& value)
	{
        if (!value.is_number_integer()) return;
        const auto state = ReadCommandInteger(value.get<double>(), std::nullopt, std::nullopt);
        std::lock_guard lock(m_StateMutex);
        if (state && (m_List.empty() || std::ranges::any_of(m_List, [&](const auto& item) { return item.first == *state; })))
            m_State = *state;
	}

	ListCommand::ListCommand(std::string name, std::string label, std::string description, std::vector<std::pair<int, const char*>> list, int def_val) :
	    Command(name, label, description, 0),
	    m_State(def_val),
	    m_List(TranslateList(std::move(list)))
	{
	}

	int ListCommand::GetState()
	{
		std::lock_guard lock(m_StateMutex);
		return m_State;
	}

	void ListCommand::SetState(int state)
	{
        {
            std::lock_guard lock(m_StateMutex);
            if (!m_List.empty() && !std::ranges::any_of(m_List, [&](const auto& item) { return item.first == state; })) return;
            m_State = state;
        }
        FiberPool::Push(GuardCallback([this] {
            OnChange();
        }));
		MarkDirty();
	}

	void ListCommand::SetList(std::vector<std::pair<int, const char*>> list)
	{
        auto translated = TranslateList(std::move(list));
        {
            std::lock_guard lock(m_StateMutex);
            m_List = std::move(translated);
            if (!m_List.empty() && !std::ranges::any_of(m_List, [&](const auto& item) { return item.first == m_State; }))
                m_State = m_List.front().first;
        }
        MarkDirty();
    }

    void ListCommand::ApplyProfileState(int state)
    {
        {
            std::lock_guard lock(m_StateMutex);
            if (!m_List.empty() && !std::ranges::any_of(m_List, [&](const auto& item) { return item.first == state; })) return;
            if (m_State == state) return;
            m_State = state;
        }
        OnChange();
        MarkDirty();
    }

    std::vector<std::pair<int, std::string>> ListCommand::GetList()
	{
		std::lock_guard lock(m_StateMutex);
		return m_List;
	}
}
