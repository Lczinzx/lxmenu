#pragma once
#include <cstdint>
#include <string>
namespace rage{
struct scrProgram{};
struct scrThread{
 enum class State{IDLE};struct Context{std::uint32_t m_StackPointer=0,m_ProgramCounter=0;State m_State=State::IDLE;};
 void* m_Stack=nullptr;Context m_Context;
};
struct tlsContext{scrThread* m_CurrentScriptThread=nullptr;bool m_ScriptThreadActive=false;inline static bool available=true;static tlsContext* Get(){static tlsContext value;return available?&value:nullptr;}};
}
namespace YimMenu::DispatchTest{
inline std::uint64_t stack[20]{};
inline rage::scrThread thread{stack,{}},outerThread{};
inline rage::scrProgram program;
inline bool threadAvailable=true,programAvailable=true;
inline std::uint32_t cachedAddress=0,scannedAddress=0;
inline int vmCalls=0,scans=0;
inline bool throwVm=false;
inline std::uint64_t arg0=0,arg1=0,result=91;
}
