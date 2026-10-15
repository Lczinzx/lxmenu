#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <functional>
#include <memory>
#include <utility>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include "core/util/Joaat.hpp"
#include "../../src/game/gta/Network.cpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;using namespace YimMenu::Network;using namespace JoinTest;
 rage::rlSessionInfo a{},b{};a.m_SessionId=7;b.m_SessionId=8;
 auto host=[](){rage::scrNativeCallContext ctx;handler(&ctx);return ctx.result;};
 JoinSessionInfo(&a);LaunchJoinType(JoinType::CLOSED_FRIENDS);int before=joinCalls;int orig=originalCalls;host();
 check(joinCalls==before&&originalCalls==orig+1&&mode==JoinType::CLOSED_FRIENDS,"different explicit join type cancels old specific target");
 JoinSessionInfo(&a);check(host()==1&&lastTarget==7,"specific join still dispatches the intended target");
 before=joinCalls;orig=originalCalls;host();check(joinCalls==before&&originalCalls==orig+1,"specific target is consumed once only");
 JoinSessionInfo(&a);JoinSessionInfo(&b);host();check(lastTarget==8,"newer specific request replaces older target");
 dispatch=false;int warningBefore=warnings;JoinSessionInfo(&a);before=joinCalls;host();
 check(joinCalls==before&&warnings==warningBefore+1,"dispatch failure clears pending target and reports failure");dispatch=true;
 globalAvailable=false;JoinSessionInfo(&a);before=joinCalls;host();check(joinCalls==before,"unavailable join global does not retain a target");globalAvailable=true;
 JoinSessionInfo(&a);JoinSessionInfo(nullptr);host();check(lastTarget==7,"null session info preserves a valid request");
 JoinSessionInfo(&a);transition=1;JoinSessionInfo(&b);transition=0;host();check(lastTarget==7,"busy transition preserves existing target and rejects replacement");
 JoinSessionInfo(&a);switching=true;JoinSessionInfo(&b);switching=false;host();check(lastTarget==7,"player switch rejects replacement without breaking existing target");
 joinSuccess=false;JoinSessionInfo(&a);orig=originalCalls;check(host()==0&&originalCalls==orig+1,"failed specific join falls back to original host handler");
 before=joinCalls;host();check(joinCalls==before,"failed specific target is not retried on the next callback");joinSuccess=true;
 JoinSessionInfo(&a);transition=1;int queriesBefore=queryCalls;JoinRockstarId(999);transition=0;host();
 check(lastTarget==7&&queryCalls==queriesBefore,"busy RID request preserves an in-flight target without starting a query");
 asyncQuery=true;onYield=[](){LaunchJoinType(JoinType::INVITE_ONLY);};before=clouds;JoinRockstarId(123);orig=originalCalls;before=joinCalls;host();
 check(mode==JoinType::INVITE_ONLY&&joinCalls==before&&originalCalls==orig+1&&tasks.empty(),"late RID result cannot override a newer explicit request and task finishes safely");
 onYield=[](){asyncQuery=false;JoinRockstarId(456);};JoinRockstarId(123);host();check(lastTarget==456,"late RID result cannot override a newer RID result");
 asyncQuery=false;JoinRockstarId(789);host();check(lastTarget==789,"ordinary successful RID lookup still joins intended session");
 queryAvailable=false;JoinRockstarId(100);before=joinCalls;host();check(joinCalls==before,"failed RID query does not leave a join target");queryAvailable=true;
 querySuccess=false;JoinRockstarId(100);before=joinCalls;host();check(joinCalls==before,"rejected RID query does not start transition");querySuccess=true;
 onJoin=[&]{JoinSessionInfo(&b);};JoinSessionInfo(&a);host();host();check(lastTarget==8,"callback consumption does not erase a newer reentrant request");
 onDispatch=[](){LaunchJoinType(JoinType::JOIN_CREW);};JoinSessionInfo(&a);before=joinCalls;host();
 check(mode==JoinType::JOIN_CREW&&joinCalls==before,"reentrant transition dispatch keeps newer join type and cancels older target");
}
