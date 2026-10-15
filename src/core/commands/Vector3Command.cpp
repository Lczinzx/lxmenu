#include "Vector3Command.hpp"
#include "core/backend/FiberPool.hpp"
#include "NumericState.hpp"

namespace YimMenu
{
	void Vector3Command::OnCall()
	{
	}

	void Vector3Command::SaveState(nlohmann::json& value)
	{
		const auto state = GetState();
		value = nlohmann::json::object();
		value["x"] = state.x;
		value["y"] = state.y;
		value["z"] = state.z;
	}

	void Vector3Command::LoadState(nlohmann::json& value)
	{
		if (const auto decoded = ReadCommandComponents<3>(value, {"x", "y", "z"}))
		{
			std::lock_guard lock(m_StateMutex);
			m_State = {(*decoded)[0], (*decoded)[1], (*decoded)[2]};
		}
	}

	Vector3Command::Vector3Command(std::string name, std::string label, std::string description, rage::fvector3 def_val) :
	    Command(name, label, description, 0),
	    m_State(def_val)
	{
	}

	rage::fvector3 Vector3Command::GetState()
	{
		std::lock_guard lock(m_StateMutex);
		return m_State;
	}

	void Vector3Command::SetState(const rage::fvector3& state)
	{
		if (!std::isfinite(state.x) || !std::isfinite(state.y) || !std::isfinite(state.z)) return;
		{
			std::lock_guard lock(m_StateMutex);
			m_State = state;
		}
		FiberPool::Push(GuardCallback([this] {
			OnChange();
		}));
		MarkDirty();
	}
}
