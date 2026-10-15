#include "IntCommand.hpp"
#include "core/backend/FiberPool.hpp"
#include "NumericState.hpp"

namespace YimMenu
{
	void IntCommand::OnCall()
	{
	}

	void IntCommand::SaveState(nlohmann::json& value)
	{
		value = GetState();
	}

	void IntCommand::LoadState(nlohmann::json& value)
	{
		std::lock_guard lock(m_StateMutex);
		if (value.is_number())
			if (const auto state = ReadCommandInteger(value.get<double>(), m_Min, m_Max))
				m_State = *state;
	}

	IntCommand::IntCommand(std::string name, std::string label, std::string description, std::optional<int> min, std::optional<int> max, int def_val) :
	    Command(name, label, description, 0),
	    m_Min(min),
	    m_Max(max),
	    m_State(ClampCommandValue(def_val, min, max))
	{
	}

	int IntCommand::GetState()
	{
		std::lock_guard lock(m_StateMutex);
		return m_State;
	}

	void IntCommand::SetState(int state)
	{
		{
			std::lock_guard lock(m_StateMutex);
			m_State = ClampCommandValue(state, m_Min, m_Max);
		}
		FiberPool::Push(GuardCallback([this] {
			OnChange();
		}));
		MarkDirty();
	}

	std::optional<int> IntCommand::GetMinimum()
	{
		std::lock_guard lock(m_StateMutex);
		return m_Min;
	}

	std::optional<int> IntCommand::GetMaximum()
	{
		std::lock_guard lock(m_StateMutex);
		return m_Max;
	}
}
