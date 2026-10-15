#include "core/util/Joaat.hpp"
#include "Command.hpp"
#include "Commands.hpp"
#include "core/frontend/Localization.hpp"
#include "core/frontend/QuickAccess.hpp"

namespace YimMenu
{
	Command::Command(std::string name, std::string label, std::string description, int num_args) :
	    m_Name(name),
	    m_Label(Localization::Translate(label)),
	    m_Description(Localization::Translate(description)),
	    m_NumArgs(num_args),
	    m_Hash(Joaat(name))
	{
		Commands::AddCommand(this);
	}

	void Command::Call()
	{
		QuickAccess::Get().Record(m_Name);
		OnCall();
	}

	void Command::MarkDirty()
	{
		QuickAccess::Get().Record(m_Name);
		Commands::MarkDirty();
	}
}
