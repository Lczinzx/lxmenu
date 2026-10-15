#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
#include <type_traits>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include "../../src/game/gta/ScriptFunction.cpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;using namespace DispatchTest;
 ScriptFunction call(1,ScriptPointer("probe","pattern"));
 threadAvailable=false;check(!call.TryCall()&&vmCalls==0,"TryCall reports missing script thread without dispatch");threadAvailable=true;
 programAvailable=false;check(!call.TryCall()&&vmCalls==0,"TryCall reports missing script program without dispatch");programAvailable=true;
 check(!call.TryCall()&&vmCalls==0&&scans==1,"TryCall reports unavailable script function address");
 cachedAddress=42;auto tls=rage::tlsContext::Get();tls->m_CurrentScriptThread=&outerThread;tls->m_ScriptThreadActive=true;
 check(call.TryCall(std::uint64_t{12},std::uint64_t{34})&&vmCalls==1&&arg0==12&&arg1==34,"TryCall still dispatches packed arguments when script is available");
 check(tls->m_CurrentScriptThread==&outerThread&&tls->m_ScriptThreadActive,"successful dispatch restores original script context");
 result=123;check(call.Call<std::uint64_t>()==123,"existing typed Call API preserves return value");
 call.Call<void>();check(vmCalls==3,"existing void Call API still dispatches");
 std::uint64_t returned=0;call.Invoke({},&returned,sizeof(returned));check(vmCalls==4&&returned==123,"existing Invoke API still returns VM result");
 programAvailable=false;check(!call.TryCall()&&vmCalls==4,"cached function address does not bypass current program availability");
}
