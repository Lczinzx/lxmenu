#include "ColorCommand.hpp"
#include "core/backend/FiberPool.hpp"
#include "NumericState.hpp"

namespace
{
	bool AreColorsEqual(ImVec4 col1, ImVec4 col2)
	{
		return col1.x == col2.x && col1.y == col2.y && col1.z == col2.z && col1.w == col2.w;
	}
}

namespace YimMenu
{
	void ColorCommand::OnCall()
	{
	}

	void ColorCommand::SaveState(nlohmann::json& value)
	{
		const auto state = GetState();
		value = nlohmann::json::object();
		value["r"] = state.x;
		value["g"] = state.y;
		value["b"] = state.z;
		value["a"] = state.w;
	}

	void ColorCommand::LoadState(nlohmann::json& value)
	{
		if (const auto decoded = ReadCommandComponents<4>(value, {"r", "g", "b", "a"}, true))
		{
			std::lock_guard lock(m_StateMutex);
			m_State = {(*decoded)[0], (*decoded)[1], (*decoded)[2], (*decoded)[3]};
		}
	}

	ColorCommand::ColorCommand(std::string name, std::string label, std::string description, ImVec4 color) :
	    Command(name, label, description, 0),
	    m_State(color)
	{
	}

	ImVec4 ColorCommand::GetState()
	{
		std::lock_guard lock(m_StateMutex);
		return m_State;
	}

	void ColorCommand::SetState(ImVec4 state)
	{
		if (!std::isfinite(state.x) || !std::isfinite(state.y) || !std::isfinite(state.z) || !std::isfinite(state.w)) return;
		{
			std::lock_guard lock(m_StateMutex);
			if (AreColorsEqual(m_State, state)) return;
			m_State = state;
		}
		FiberPool::Push(GuardCallback([this] {
			OnChange();
		}));
		MarkDirty();
	}
}
