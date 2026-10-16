#include "core/hooking/DetourHook.hpp"
#include "game/backend/NativeHooks.hpp"
#include "game/backend/ScriptPatches.hpp"
#include "game/hooks/Hooks.hpp"

#include "types/script/scrProgram.hpp"

namespace YimMenu::Hooks
{
	void Script::InitNativeTables(rage::scrProgram* program)
	{
		// Restore and retire the previous table before the game rebuilds it.
		// Registration after the original call then captures fresh handlers.
		if (g_Running && program) NativeHooks::UnregisterProgram(program);
		BaseHook::Get<Script::InitNativeTables, DetourHook<decltype(&Script::InitNativeTables)>>()->Original()(program);
		if (g_Running && program)
		{
			if (program->m_CodeBlocks && program->m_CodeSize)
			{
				NativeHooks::RegisterProgram(program);
				ScriptPatches::RegisterProgram(program);
			}
			else
			{
				// printing name causes crash
				// LOGF(VERBOSE, "InitNativeTables: skipping SHV script {}", program->m_Name);
			}
		}
	}
}
