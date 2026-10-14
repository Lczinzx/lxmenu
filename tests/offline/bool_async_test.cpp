#include <unordered_map>
#include <vector>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <condition_variable>
#include <utility>
#include "../../src/core/commands/Command.hpp"
#include "../../src/core/commands/Commands.hpp"
namespace YimMenu {
Command::Command(std::string n,std::string l,std::string d,int a):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){}
void Command::MarkDirty(){}
IStateSerializer::IStateSerializer(const std::string& n):m_SerComponentName(n),m_IsDirty(false){}
Commands::Commands():IStateSerializer("test"){}
void Commands::SaveStateImpl(nlohmann::json&){}
void Commands::LoadStateImpl(nlohmann::json&){}
void Commands::AddBoolCommandImpl(BoolCommand*){}
}
#include "../../src/core/commands/BoolCommand.cpp"
#include "../../src/core/commands/IntCommand.cpp"
struct Toggle:YimMenu::BoolCommand {
using BoolCommand::BoolCommand;
int enables=0,disables=0;bool active=false,badRestore=false;
std::function<void()> duringEnable,duringDisable;
void OnEnable()override{++enables;active=true;if(auto cb=std::exchange(duringEnable,{}))cb();}
void OnDisable()override{++disables;if(!active)badRestore=true;active=false;if(auto cb=std::exchange(duringDisable,{}))cb();}
};
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
using namespace YimMenu;
Toggle a("a","","");a.SetState(true);a.SetState(false);
check(FiberPool::jobs.size()==1&&!a.IsReady(),"rapid toggles keep one pending worker");
FiberPool::RunNext();check(a.IsReady()&&!a.active&&a.enables==0&&a.disables==0&&!a.badRestore,"cancelled enable never restores an uninitialized snapshot");
a.SetState(true);a.SetState(false);a.SetState(true);FiberPool::RunNext();
check(a.active&&a.GetState()&&a.IsReady()&&a.enables==1,"toggle burst applies only final requested state with LIFO jobs");
a.SetState(false);a.SetState(true);FiberPool::RunNext();check(a.active&&a.disables==0&&a.IsReady(),"cancelled disable preserves already applied state");
a.SetState(false);FiberPool::RunNext();check(!a.active&&a.disables==1&&!a.badRestore,"actual disable restores exactly once");
Toggle b("b","","");b.duringEnable=[&]{b.SetState(false);check(!b.IsReady(),"state change during callback remains pending");};
b.SetState(true);FiberPool::RunNext();check(!b.active&&b.IsReady()&&b.enables==1&&b.disables==1&&FiberPool::jobs.empty(),"reentrant state change is reconciled by the same worker");
b.SetState(true);FiberPool::RunNext();b.duringDisable=[&]{b.SetState(true);};b.SetState(false);FiberPool::RunNext();
check(b.active&&b.GetState()&&b.IsReady()&&!b.badRestore,"re-enable during restoration waits for restoration to finish");
Toggle c("c","","",true);check(!c.IsReady(),"default enabled option waits for initialization");c.Initialize();c.Initialize();
check(c.active&&c.enables==1&&c.IsReady(),"repeated initialization does not overwrite saved state");
c.Shutdown();c.SetState(false);check(!c.active&&c.disables==1&&!c.IsReady()&&FiberPool::jobs.empty(),"shutdown restores applied state and rejects further requests");
Toggle d("d","","");d.Shutdown();check(d.disables==0&&!d.badRestore,"shutdown does not restore an unapplied feature");
Toggle e("e","","");std::mutex gate;std::condition_variable signal;bool entered=false,resume=false;
e.duringEnable=[&]{std::unique_lock lock(gate);entered=true;signal.notify_one();signal.wait(lock,[&]{return resume;});};
e.SetState(true);std::thread worker([]{FiberPool::RunNext();});
{std::unique_lock lock(gate);signal.wait(lock,[&]{return entered;});}
e.SetState(false);bool pending=!e.IsReady();
{std::lock_guard lock(gate);resume=true;}signal.notify_one();worker.join();
check(pending&&!e.active&&e.IsReady()&&e.enables==1&&e.disables==1,"UI change during running callback stays pending until restoration completes");
int callbacks=0;
{auto removed=std::make_unique<Toggle>("removed","","");removed->duringEnable=[&]{++callbacks;};removed->SetState(true);}
FiberPool::RunNext();check(callbacks==0,"queued boolean callback is skipped after command destruction");
struct Number:IntCommand{int& count;Number(int& n):IntCommand("number","",""),count(n){}void OnChange()override{++count;}};
{auto removed=std::make_unique<Number>(callbacks);removed->SetState(5);}
FiberPool::RunNext();check(callbacks==0,"queued numeric callback is skipped after command destruction");
std::function<void()> oldCallback;
{Number removed(callbacks);oldCallback=removed.GuardCallback([&]{++callbacks;});}
Number replacement(callbacks);oldCallback();replacement.SetState(6);FiberPool::RunNext();
check(callbacks==1,"replacement command does not revive old callback and accepts its own callback");
}
