#pragma once
#include "JoinTestState.hpp"
namespace YimMenu {
struct ScriptPointer{ScriptPointer(const char*,const char*){}};
struct ScriptFunction{
 ScriptFunction(unsigned,ScriptPointer){}
 bool TryCall(){++JoinTest::clouds;if(auto cb=std::exchange(JoinTest::onDispatch,{}))cb();return JoinTest::dispatch;}
 template<typename T>void Call(){(void)TryCall();}
};
}
