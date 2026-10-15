#include "FloatCommand.hpp"
#include "core/backend/FiberPool.hpp"
#include "NumericState.hpp"

namespace YimMenu
{
	void FloatCommand::OnCall()
	{
	}

	void FloatCommand::SaveState(nlohmann::json& value)
	{
		value = GetState();
	}

	void FloatCommand::LoadState(nlohmann::json& value)
	{
		std::lock_guard lock(m_StateMutex);
		if (value.is_number())
			if (const auto state = ReadCommandFloat(value.get<double>(), m_Min, m_Max))
				m_State = *state;
	}

	FloatCommand::FloatCommand(std::string name, std::string label, std::string description, std::optional<float> min, std::optional<float> max, float def_val) :
	    Command(name, label, description, 0),
	    m_Min(min),
	    m_Max(max),
	    m_State(ReadCommandFloat(def_val, min, max).value_or(ClampCommandValue(0.0f, min, max)))
	{
	}

	float FloatCommand::GetState()
	{
		std::lock_guard lock(m_StateMutex);
		return m_State;
	}

	void FloatCommand::SetState(float state)
	{
		{
			std::lock_guard lock(m_StateMutex);
			const auto normalized = ReadCommandFloat(state, m_Min, m_Max);
			if (!normalized) return;
			m_State = *normalized;
		}
		FiberPool::Push(GuardCallback([this] {
			OnChange();
		}));
		MarkDirty();
	}

	std::optional<float> FloatCommand::GetMinimum()
	{
		std::lock_guard lock(m_StateMutex);
		return m_Min;
	}

	std::optional<float> FloatCommand::GetMaximum()
	{
		std::lock_guard lock(m_StateMutex);
		return m_Max;
	}
}
