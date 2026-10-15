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
 check(call.Call<std::uint64_t>()==0&&call.Call<void*>()==nullptr,"unavailable typed dispatch returns initialized zero or null rather than uninitialized storage");
 programAvailable=true;bool exactRestore=true;
 for (bool pointerPresent:{false,true})for(bool active:{false,true}){
  auto* previous=pointerPresent?&outerThread:nullptr;tls->m_CurrentScriptThread=previous;tls->m_ScriptThreadActive=active;
  exactRestore &= call.TryCall()&&tls->m_CurrentScriptThread==previous&&tls->m_ScriptThreadActive==active;
 }
 check(exactRestore,"dispatch preserves all four original thread-pointer and active-flag combinations exactly");
 tls->m_CurrentScriptThread=&outerThread;tls->m_ScriptThreadActive=false;throwVm=true;bool threw=false;
 try{call.TryCall();}catch(const std::runtime_error&){threw=true;}
 check(threw&&tls->m_CurrentScriptThread==&outerThread&&!tls->m_ScriptThreadActive,"VM exception restores both original TLS fields before propagating");throwVm=false;
 const auto oldStack=thread.m_Stack;thread.m_Stack=nullptr;const auto before=vmCalls;
 check(!call.TryCall()&&call.Call<std::uint64_t>()==0&&vmCalls==before,"missing script stack rejects dispatch without entering the VM");thread.m_Stack=oldStack;
 rage::tlsContext::available=false;
 check(!call.TryCall()&&call.Call<void*>()==nullptr&&vmCalls==before,"missing TLS context also rejects dispatch with a deterministic typed default");rage::tlsContext::available=true;
 check(call.TryCall()&&vmCalls==before+1,"ordinary dispatch recovers after unavailable context and VM exception");
}
