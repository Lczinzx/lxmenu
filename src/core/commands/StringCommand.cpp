#include "StringCommand.hpp"

namespace YimMenu
{
	void StringCommand::OnCall()
	{
	}

	void StringCommand::SaveState(nlohmann::json& value)
	{
		value = GetString();
	}

	void StringCommand::LoadState(nlohmann::json& value)
	{
		auto decoded = value.get<std::string>();
		std::lock_guard lock(m_StateMutex);
		m_StringValue = std::move(decoded);
	}

	StringCommand::StringCommand(std::string name, std::string label, std::string description, std::string defaultValue) :
	    Command(name, label, description, 0),
	    m_StringValue(defaultValue)
	{
	}

	std::string StringCommand::GetString() const
	{
		std::lock_guard lock(m_StateMutex);
		return m_StringValue;
	}

	void StringCommand::SetStringValue(const std::string& value)
	{
		{
			std::lock_guard lock(m_StateMutex);
			m_StringValue = value;
		}
		OnChange();
		MarkDirty();
	}
}
