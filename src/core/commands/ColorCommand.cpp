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
		value = nlohmann::json::object();
		value["r"] = m_State.x;
		value["g"] = m_State.y;
		value["b"] = m_State.z;
		value["a"] = m_State.w;
	}

	void ColorCommand::LoadState(nlohmann::json& value)
	{
		if (const auto decoded = ReadCommandComponents<4>(value, {"r", "g", "b", "a"}, true))
			m_State = {(*decoded)[0], (*decoded)[1], (*decoded)[2], (*decoded)[3]};
	}

	ColorCommand::ColorCommand(std::string name, std::string label, std::string description, ImVec4 color) :
	    Command(name, label, description, 0),
	    m_State(color)
	{
	}

	ImVec4 ColorCommand::GetState()
	{
		return m_State;
	}

	void ColorCommand::SetState(ImVec4 state)
	{
		if (!std::isfinite(state.x) || !std::isfinite(state.y) || !std::isfinite(state.z) || !std::isfinite(state.w)) return;
		if (!AreColorsEqual(m_State, state))
		{
			m_State = state;
			FiberPool::Push(GuardCallback([this] {
				OnChange();
			}));
			MarkDirty();
		}
	}
}
