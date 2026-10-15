#include "RandomEventsTest.hpp"
#include <iostream>
#include <stdexcept>
#include "../../src/game/frontend/submenus/Network/RandomEvents.cpp"
using namespace YimMenu;
using namespace YimMenu::Submenus;
namespace Test=YimMenu::RandomTest;
void Check(bool value,const char* text){if(!value)throw std::runtime_error(text);std::cout<<"PASS "<<text<<'\n';}
void Setup()
{
    Test::online=true;Test::transitioning=Test::switching=false;g_Running=true;Test::slot=0;Test::hasPed=true;
    Test::clients={};Test::server={};Test::locals={};Test::clientsPtr=&Test::clients;Test::serverPtr=&Test::server;Test::localsPtr=&Test::locals;
    Test::freemode={};Test::freemode.m_Stack=&Test::locals;Test::freemode.m_Context.m_StackSize=(sizeof(Test::locals)+7)/8;
    Test::eventThread={};Test::eventThread.m_Context.m_ThreadId=9;Test::eventThread.m_NetComponent=&Test::net;Test::net.local=true;
    Test::freemodePtr=&Test::freemode;Test::eventPtr=&Test::eventThread;
    Test::players->assign(1,PlayerInfoSnapshot{});
    for(int event=0;event<24;++event)Test::locals.MissionData.FMMCData[event].FMMCType=100+event;
    Test::queries=Test::starts=Test::stops=Test::hostCalls=Test::teleports=Test::contextReads=0;Test::variations=3;
    Test::onQuery=Test::onYield={};Test::errors.clear();Test::jobs.clear();Test::startedTypes.clear();Test::stoppedTypes.clear();
    Test::click.clear();Test::checkbox.clear();Test::inputLabel.clear();Test::selected=-1;Test::disabled.clear();
    Pointers.IsSessionStarted=&Test::online;Pointers.NetworkTime=&Test::time;
}
int main()
{
    std::cout << std::unitbuf;
    Setup();
    Check(!ValidEvent(-1)&&ValidEvent(0)&&ValidEvent(23)&&!ValidEvent(24),"event bounds include exactly the existing 24 entries");
    Check(Milliseconds(35791,true)==2147460000&&!Milliseconds(35792,true)&&!Milliseconds(-1,false),"minute conversion refuses overflow and negative timers");
    Check(Milliseconds(INT32_MAX,false)==INT32_MAX,"milliseconds preserve maximum int without multiplication overflow");
    Check(!LastVariation(0)&&!LastVariation(-1)&&LastVariation(3)==2,"no variation count cannot become a negative location index");
    Check(ContainsLocalRange(0x1000,16,0x1008,8)&&!ContainsLocalRange(0x1000,16,0x1001,8)&&!ContainsLocalRange(0x1000,16,0x1078,16),"local storage bounds reject unaligned and truncated script stack ranges");
    Check(Remaining(1000,500,UINT32_MAX-499,true)=="00:00"&&Remaining(1000,10,0,false)=="N/D","remaining time handles timer wrap and uninitialized timers");
    auto context=ReadContext();Check(bool(context),"actual context adapter accepts initialized local freemode");
    Test::slot=-1;Check(!ReadContext(),"negative local player index is rejected before global indexing");
    Test::slot=32;Check(!ReadContext(),"local player index past 31 is rejected before global indexing");
    Test::slot=0;Test::transitioning=true;Check(!ReadContext(),"session transition blocks event access");
    Test::transitioning=false;Test::switching=true;Check(!ReadContext(),"character switch blocks event access");
    Test::switching=false;Test::server.InitState=eRandomEventInitState::INITIALIZING;Check(!ReadContext(),"uninitialized event server is refused");
    Test::server.InitState=eRandomEventInitState::INITIALIZED;Test::freemode.m_Context.m_StackSize=1;Check(!ReadContext(),"actual context rejects local structure outside script stack");
    Setup();Test::freemode.m_Context.m_State=rage::scrThread::State::KILLED;Check(!ReadContext(),"killed freemode thread is refused");
    Setup();Test::players->clear();Check(!ReadContext(),"missing strong local player identity blocks event actions");
    Setup();auto snapshot=Capture(4,7);Check(snapshot.ready&&snapshot.event==4&&snapshot.selection==7&&snapshot.maxVariation==2,"snapshot owns event selection and successful variation range");
    Test::variations=0;snapshot=Capture(0,1);Check(snapshot.ready&&!snapshot.variationsReady,"missing script-function result leaves start unavailable");
    Setup();Test::onQuery=[]{++Test::freemode.m_Context.m_ThreadId;};snapshot=Capture(0,1);Check(!snapshot.ready,"context changed by variation query cannot publish stale pointers");
    Setup();snapshot=Capture(2,1);const auto original=Test::locals.EventData[2].InactiveTime;
    auto stale=snapshot;stale.capturedAt-=3s;Execute(Action::Cooldown,stale,0,1);
    Check(Test::locals.EventData[2].InactiveTime==original&&!Test::errors.empty(),"expired queued snapshot cannot write a timer");
    ++Test::players->front().identity.generation;Execute(Action::Cooldown,snapshot,0,1);
    Check(Test::locals.EventData[2].InactiveTime==original,"player generation change cancels queued timer edit");
    Setup();snapshot=Capture(2,1);Execute(Action::Cooldown,snapshot,0,35792,true);
    Check(Test::locals.EventData[2].InactiveTime==original,"timer overflow is rejected by the actual action adapter");
    Execute(Action::Cooldown,snapshot,0,3,true);Execute(Action::Availability,snapshot,0,1234,false);
    Check(Test::locals.EventData[2].InactiveTime==180000&&Test::locals.EventData[2].AvailableTime==1234&&Test::locals.EventData[0].AvailableTime==900000,"timer edits affect only captured event and intended field");
    Setup();snapshot=Capture(2,1);Execute(Action::Start,snapshot,3);Check(!Test::starts,"out-of-range location cannot start an event");
    Execute(Action::Start,snapshot,2);Check(Test::starts==1&&Test::startedTypes==std::vector<int>{102},"start uses captured event and valid location");
    Setup();snapshot=Capture(1,1);Test::onQuery=[]{++Test::players->front().identity.epoch;};Execute(Action::Start,snapshot,0);
    Check(!Test::starts,"epoch change inside fresh variation query cancels start before event dispatch");
    Setup();snapshot=Capture(0,1);Test::onYield=[]{Test::serverPtr=nullptr;};Execute(Action::Start,snapshot,0);
    Check(Test::starts==1,"session globals removed during post-start yield are not dereferenced afterward");
    Setup();Test::server.EventData[1].State=eRandomEventState::AVAILABLE;snapshot=Capture(1,1);Execute(Action::Stop,snapshot);
    Check(Test::server.EventData[1].State==eRandomEventState::CLEANUP,"stop preserves available-event cleanup behavior");
    Setup();Test::server.EventData[1].State=eRandomEventState::ACTIVE;snapshot=Capture(1,1);++Test::eventThread.m_Context.m_ThreadId;Execute(Action::Stop,snapshot);Execute(Action::Host,snapshot);
    Check(!Test::stops&&!Test::hostCalls,"replaced active event thread rejects both queued stop and host actions");
    snapshot=Capture(1,1);Execute(Action::Stop,snapshot);Check(Test::stops==1&&Test::stoppedTypes.front()==randomEventScripts[1],"fresh active thread executes existing stop function for captured event");
    Execute(Action::Host,snapshot);Check(Test::hostCalls==1,"fresh active event thread preserves host command dispatch");
    Setup();Test::server.EventData[0].State=eRandomEventState::CLEANUP;Test::server.EventData[0].TriggerPosition={1,2,3};snapshot=Capture(0,1);Execute(Action::Teleport,snapshot);
    Check(!Test::teleports,"cleanup state cannot teleport to expired trigger coordinates");
    Test::server.EventData[0].State=eRandomEventState::AVAILABLE;snapshot=Capture(0,1);Execute(Action::Teleport,snapshot);Check(Test::teleports==1,"valid available event retains local teleport behavior");
    Test::server.EventData[0].TriggerPosition.x=std::numeric_limits<float>::infinity();snapshot=Capture(0,1);Execute(Action::Teleport,snapshot);Check(Test::teleports==1,"nonfinite trigger coordinate is rejected");

    Setup();ScriptPatches::created.clear();auto menu=BuildRandomEventsMenu();
    Check(ScriptPatches::created.empty(),"constructing random-events category does not create or enable startup script patches");
    auto render=Test::renders.back();render();Check(Test::queries==0&&Test::contextReads==0&&!Test::jobs.empty(),"render only queues snapshot work and does not call game or script APIs");
    Test::Drain();const auto reads=Test::contextReads;Test::click="Iniciar evento";render();
    Check(Test::starts==0&&Test::contextReads==reads&&!Test::jobs.empty(),"actual start button queues work without dispatching from render thread");
    Test::selected=1;render();Test::Drain();
    Check(Test::startedTypes==std::vector<int>{100},"changing event after click cannot retarget queued start");
    Test::Drain();render();Test::Drain();
    Check(ScriptPatches::created.empty(),"normal rendering and event actions leave coordinate acceleration disabled by default");

    Setup();auto& state=GetState();state.fastDesired=state.fastWorker=false;state.patches={};ScriptPatches::created.clear();
    context=ReadContext();RequestFastCoordinates(true,0,context.identity);int yields=0;
    Test::onYield=[&]{if(++yields==1)RequestFastCoordinates(true,1,context.identity);else RequestFastCoordinates(false,1,context.identity);};
    Test::Drain();
    Check(ScriptPatches::created.size()==2&&ScriptPatches::created[0].first==randomEventScripts[0]&&ScriptPatches::created[1].first==randomEventScripts[1],"opt-in acceleration patches only requested event scripts");
    Check(!ScriptPatches::created[0].second->enabled&&!ScriptPatches::created[1].second->enabled&&!state.fastWorker,"event change and opt-out restore all enabled coordinate patches");
    Test::onYield=[]{Test::transitioning=true;};RequestFastCoordinates(true,1,context.identity);Test::Drain();
    Check(!state.fastDesired&&!state.fastWorker&&!ScriptPatches::created.back().second->enabled,"transition during acceleration automatically disables and restores its patch");
    Setup();Test::onYield=[]{g_Running=false;};context=ReadContext();RequestFastCoordinates(true,1,context.identity);Test::Drain();
    Check(!state.fastDesired&&!state.fastWorker&&!ScriptPatches::created.back().second->enabled,"menu stop exits coordinate worker and restores patch");
}
