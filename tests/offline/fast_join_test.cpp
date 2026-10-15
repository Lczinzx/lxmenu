#include <iostream>
#include <stdexcept>
#include "FastJoinTest.hpp"
#ifndef FAST_JOIN_SOURCE
#define FAST_JOIN_SOURCE "../../src/game/features/network/FastJoin.cpp"
#endif
#include FAST_JOIN_SOURCE
void Check(bool value,const char* text){if(!value)throw std::runtime_error(text);std::cout<<"PASS "<<text<<'\n';}
int main()
{
    using namespace YimMenu;using namespace FastJoinTest;using namespace Features;
    rage::scrNativeCallContext context;
    BroadcastHook(&context);
    Check(originalCalls==1&&!reads&&context.result==0,"disabled fast join uses original broadcast result without reading globals");
    _FastJoin.SetState(true);_FastJoin.SetState(false);_FastJoin.SetState(true);
    Check(hooks==3,"existing hooks register once across enable cycles");
    available=nullptr;originalCalls=0;BroadcastHook(&context);
    Check(originalCalls==1&&context.result==0,"missing freemode globals use original false result without dereference");
    originalResult=true;originalCalls=0;BroadcastHook(&context);
    Check(originalCalls==1&&context.result==1,"missing freemode globals also preserve original true result");
    available=&state;originalResult=false;originalCalls=0;BroadcastHook(&context);
    Check(!originalCalls&&context.result==1&&state.FreemodeState==eFreemodeState::RUNNING&&state.CayoPericoStrandedAnimalChoice==1,
        "valid freemode context preserves existing fast-join behavior");
    state={};script="am_launcher"_J;reads=0;BroadcastHook(&context);
    Check(!reads&&context.result==1&&state.FreemodeState==eFreemodeState::INVALID,"other supported scripts retain their existing path without freemode writes");
    script="freemode"_J;
    for(auto flag:{&activity,&transition,&toGame,&host})
    {
        *flag=true;originalCalls=0;reads=0;BroadcastHook(&context);
        if(originalCalls!=1||reads||context.result!=0)throw std::runtime_error("guard changed");
        *flag=false;
    }
    Check(true,"activity, transition, transition-to-game and script-host guards each preserve original results");
    switching=false;originalCalls=0;reads=0;BroadcastHook(&context);
    Check(originalCalls==1&&!reads&&context.result==0,"job load without player switch preserves original broadcast result");
}
