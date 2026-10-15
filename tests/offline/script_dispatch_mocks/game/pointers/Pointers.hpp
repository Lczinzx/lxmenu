#pragma once
#include "ScriptDispatchState.hpp"
namespace YimMenu{struct ScriptTestPointers{
 void* ScriptGlobals=nullptr;
 static void ScriptVM(std::uint64_t* stack,void*,rage::scrProgram*,rage::scrThread::Context* ctx){++DispatchTest::vmCalls;if(DispatchTest::throwVm)throw std::runtime_error("simulated VM failure");DispatchTest::arg0=stack[0];DispatchTest::arg1=stack[1];stack[0]=DispatchTest::result;}
};inline ScriptTestPointers Pointers;}
