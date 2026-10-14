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
		SetState(!GetState());
	}

	void BoolCommand::SaveState(nlohmann::json& value)
	{
		value = GetState();
	}

	void BoolCommand::LoadState(nlohmann::json& value)
	{
		if (value.is_boolean())
		{
			std::lock_guard lock(m_StateMutex);
			m_State = value.get<bool>();
		}
	}

	bool BoolCommand::GetState()
	{
		std::lock_guard lock(m_StateMutex);
		return m_State;
	}

	void BoolCommand::SetState(bool state)
	{
		bool enqueue = false;
		{
			std::lock_guard lock(m_StateMutex);
			if (m_ShuttingDown || state == m_State)
				return;
			m_State = state;
			if (!m_TransitionQueued)
			{
				m_TransitionQueued = true;
				enqueue = true;
			}
		}

		// One worker per command: a LIFO job pool must not reorder its callbacks.
		if (enqueue)
			FiberPool::Push(GuardCallback([this] { ApplyPendingState(); }));
		MarkDirty();
	}

	void BoolCommand::ApplyPendingState()
	{
		while (true)
		{
			bool target;
			{
				std::lock_guard lock(m_StateMutex);
				target = m_ShuttingDown ? false : m_State;
				if (target == m_AppliedState)
				{
					m_TransitionQueued = false;
					return;
				}
			}

			// Callbacks may yield or request another state; never hold this lock there.
			if (target)
				OnEnable();
			else
				OnDisable();

			std::lock_guard lock(m_StateMutex);
			m_AppliedState = target;
		}
	}

	void BoolCommand::Initialize()
	{
		{
			std::lock_guard lock(m_StateMutex);
			if (m_ShuttingDown || m_TransitionQueued)
				return;
			m_TransitionQueued = true;
		}
		ApplyPendingState();
	}

	bool BoolCommand::IsReady()
	{
		std::lock_guard lock(m_StateMutex);
		return !m_ShuttingDown && !m_TransitionQueued && m_State == m_AppliedState;
	}

	void BoolCommand::Shutdown()
	{
		{
			std::lock_guard lock(m_StateMutex);
			m_ShuttingDown = true;
			if (m_TransitionQueued)
				return;
			m_TransitionQueued = true;
		}
		ApplyPendingState();
	}
}
