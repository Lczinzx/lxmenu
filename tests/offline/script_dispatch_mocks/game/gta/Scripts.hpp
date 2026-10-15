#pragma once
#include "ScriptDispatchState.hpp"
namespace YimMenu{struct Scripts{static rage::scrThread* FindScriptThread(unsigned){return DispatchTest::threadAvailable?&DispatchTest::thread:nullptr;}static rage::scrProgram* FindScriptProgram(unsigned){return DispatchTest::programAvailable?&DispatchTest::program:nullptr;}};}
