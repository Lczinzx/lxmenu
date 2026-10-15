#include "ScriptFunction.hpp"
#include "game/backend/ScriptPointers.hpp"
#include "game/pointers/Pointers.hpp"
#include "game/gta/Scripts.hpp"
#include "game/gta/ScriptPointer.hpp"
#include "types/script/scrThread.hpp"
#include "types/script/scrProgram.hpp"
#include "types/rage/tlsContext.hpp"

namespace YimMenu
{
	ScriptFunction::ScriptFunction(const joaat_t script, ScriptPointer ptr) :
	    m_Script(script),
	    m_Pointer(ptr),
	    m_Pc(0)
	{
	}

	bool ScriptFunction::CallImpl(const std::vector<uint64_t>& args, void* returnValue, std::uint32_t returnSize)
	{
		auto thread = Scripts::FindScriptThread(m_Script);
		auto program = Scripts::FindScriptProgram(m_Script);

		if (!thread || !program || !thread->m_Stack)
			return false;

		if (!m_Pc)
		{
			if (auto address = ScriptPointers::GetPointer(m_Script, Joaat(m_Pointer.GetName())))
			{
				m_Pc = address;
			}
			else
			{
				m_Pc = m_Pointer.Scan(program).As<std::uint32_t>();
				ScriptPointers::CachePointer(m_Script, Joaat(m_Pointer.GetName()), m_Pc);
			}

			if (!m_Pc) // if still not valid
				return false;
		}

		auto tlsCtx = rage::tlsContext::Get();
		if (!tlsCtx) return false;
		auto stack = (std::uint64_t*)thread->m_Stack;
		struct RestoreContext
		{
			rage::tlsContext* tls;
			rage::scrThread* thread;
			bool active;
			~RestoreContext()
			{
				tls->m_CurrentScriptThread = thread;
				tls->m_ScriptThreadActive = active;
			}
		} restore{tlsCtx, tlsCtx->m_CurrentScriptThread, tlsCtx->m_ScriptThreadActive};
		tlsCtx->m_CurrentScriptThread = thread;
		tlsCtx->m_ScriptThreadActive = true;
		rage::scrThread::Context ctx = thread->m_Context;
		auto topStack = ctx.m_StackPointer;

		for (auto& arg : args)
			stack[ctx.m_StackPointer++] = arg;

		stack[ctx.m_StackPointer++] = 0;
		ctx.m_ProgramCounter = m_Pc;
		ctx.m_State = rage::scrThread::State::IDLE;

		Pointers.ScriptVM(stack, Pointers.ScriptGlobals, program, &ctx);

		if (returnValue)
			std::memcpy(returnValue, stack + topStack, returnSize);
		return true;
	}
}
