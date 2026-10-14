#include "BoolCommand.hpp"
#include "core/backend/FiberPool.hpp"
#include "Commands.hpp"

namespace YimMenu
{
	BoolCommand::BoolCommand(std::string name, std::string label, std::string description, bool def_value) :
	    Command(name, label, description, 0),
	    m_State(def_value)
	{
		Commands::AddBoolCommand(this);
	}

	void BoolCommand::OnCall()
	{
		SetState(!m_State);
	}

	void BoolCommand::SaveState(nlohmann::json& value)
	{
		value = m_State;
	}

	void BoolCommand::LoadState(nlohmann::json& value)
	{
		if (value.is_boolean()) m_State = value.get<bool>();
	}

	bool BoolCommand::GetState()
	{
		return m_State;
	}

	void BoolCommand::SetState(bool state)
	{
		if (state == m_State) return;
		m_Ready = false;
		m_State = state;
		if (state)
		{
			FiberPool::Push([this] {
				OnEnable();
				m_Ready = true;
			});
		}
		else
		{
			FiberPool::Push([this] {
				OnDisable();
				m_Ready = true;
			});
		}

		MarkDirty();
	}

	void BoolCommand::Initialize()
	{
		OnEnable();
		m_Ready = true;
	}

	void BoolCommand::Shutdown()
	{
		m_Ready = false;
		OnDisable();
	}
}
