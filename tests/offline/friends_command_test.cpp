#include <unordered_map>
#include <vector>
#include <optional>
#include <string_view>
#include <iostream>
#include <stdexcept>
#include "../../src/core/commands/Command.hpp"
#include "../../src/core/commands/Commands.hpp"
#include "../../src/core/commands/BoolCommand.hpp"
#include "FriendsTestState.hpp"
#include "../../src/game/gta/Network.hpp"
#include "JoinRequestState.hpp"
namespace YimMenu {
Command::Command(std::string n,std::string l,std::string d,int a):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){Commands::AddCommand(this);}
void Command::Call(){OnCall();}
void Command::MarkDirty(){}
IStateSerializer::IStateSerializer(const std::string& n):m_SerComponentName(n),m_IsDirty(false){}
Commands::Commands():IStateSerializer("test"){}
void Commands::SaveStateImpl(nlohmann::json&){}
void Commands::LoadStateImpl(nlohmann::json&){}
void Commands::AddBoolCommandImpl(BoolCommand*){}
void Commands::AddLoopedCommandImpl(LoopedCommand*){}
void Commands::AddCommandImpl(Command* c){m_Commands[c->GetHash()]=c;}
Command* Commands::GetCommandImpl(joaat_t h){auto it=m_Commands.find(h);return it==m_Commands.end()?nullptr:it->second;}
namespace Network {void JoinRockstarId(std::uint64_t id){
 ++FriendsTest::joinRequests;FriendsTest::lastRid=id;
 auto p=Commands::GetCommand<BoolCommand>("cheaterpool"_J),f=Commands::GetCommand<BoolCommand>("fastjoin"_J);
 FriendsTest::readyAtLaunch=!p->GetState()&&!f->GetState()&&p->IsReady()&&f->IsReady();
}
void LaunchJoinType(JoinType type){
 if(type!=JoinType::CLOSED_FRIENDS)throw std::runtime_error("wrong session type");
 ++FriendsTest::launches;
 auto p=Commands::GetCommand<BoolCommand>("cheaterpool"_J),f=Commands::GetCommand<BoolCommand>("fastjoin"_J);
 FriendsTest::readyAtLaunch=!p->GetState()&&!f->GetState()&&p->IsReady()&&f->IsReady();
}}
}
#include "../../src/core/commands/BoolCommand.cpp"
#include "../../src/core/commands/LoopedCommand.cpp"
#include "../../src/game/features/network/NormalFriendsSession.cpp"
#include "../../src/game/features/network/HomeSessionPreparation.cpp"
#include "../../src/game/features/network/CancelJoin.cpp"
#define LOGF(...) ((void)0)
#include "../../src/game/features/network/SessionDiagnostics.cpp"
struct Toggle:YimMenu::BoolCommand{using BoolCommand::BoolCommand;void OnDisable()override{++YimMenu::FriendsTest::restores;}};
void check(bool b,const char* s){if(!b)throw std::runtime_error(s);std::cout<<"PASS "<<s<<'\n';}
int main(){
 using namespace YimMenu;using namespace FriendsTest;
 Toggle pool("cheaterpool","", "",true),fast("fastjoin","","",true);pool.Initialize();fast.Initialize();
 auto run=[](){Features::_NormalFriendsSession.Call();};
 transition=1;run();check(launches==0&&pool.GetState()&&fast.GetState(),"busy transition preserves preferences");
 transition=0;switching=true;run();check(launches==0&&jobs.empty(),"player switch prevents session request");
 switching=false;run();check(launches==1&&readyAtLaunch&&restores==2&&yields==2,"actual command restores both callbacks before closed-friends launch");
 run();check(launches==2&&restores==2,"repeated request with already disabled commands requires no callbacks");
 Commands::GetCommands().erase("fastjoin"_J);run();check(launches==2,"missing dependency prevents session launch");Commands::AddCommand(&fast);
 pool.SetState(true);ScriptMgr::Yield();transitionOnYield=true;run();check(launches==2&&transition==1,"transition starting during restoration prevents second transition");
 transition=0;transitionOnYield=false;
 Toggle disabledPool("cheaterpool","",""),disabledFast("fastjoin","","");run();check(launches==3&&readyAtLaunch,"fresh disabled commands do not time out");
 Network::JoinNormalFriend(0);check(joinRequests==0,"invalid friend ID does not launch request");
 disabledPool.SetState(true);disabledFast.SetState(true);ScriptMgr::Yield();ScriptMgr::Yield();
 Network::JoinNormalFriend(987654);check(joinRequests==1&&lastRid==987654&&readyAtLaunch,"friend join uses captured RID after both configurations restore");
 transition=1;Network::JoinNormalFriend(987654);check(joinRequests==1,"busy transition blocks joining friend host");transition=0;
 disabledPool.SetState(true);ScriptMgr::Yield();skipCallbacks=true;run();check(launches==3&&warnings>0,"restoration timeout does not launch session");jobs.clear();
 skipCallbacks=false;Toggle homePool("cheaterpool","","",true),homeFast("fastjoin","","",true);homePool.Initialize();homeFast.Initialize();
 auto& home=Features::_HomeSessionPreparation;home.Initialize();int restoredBefore=restores;
 socialClub=false;home.Tick();check(homePool.GetState()&&homeFast.GetState(),"closed Social Club preserves existing preferences");
 socialClub=true;home.Tick();check(!homePool.GetState()&&!homeFast.GetState()&&homePool.IsReady()&&homeFast.IsReady()&&restores==restoredBefore+2,"opening Home prepares normal settings without launching another session");
 check(launches==3&&joinRequests==1,"Home preparation leaves invites and session selection to GTA");
 homePool.SetState(true);ScriptMgr::Yield();home.Tick();check(homePool.GetState(),"held-open overlay does not repeatedly override user settings");
 socialClub=false;home.Tick();socialClub=true;home.Tick();check(!homePool.GetState(),"reopening overlay applies normal preparation once again");
 transition=1;homePool.SetState(true);ScriptMgr::Yield();socialClub=false;home.Tick();socialClub=true;home.Tick();check(homePool.GetState(),"Home preparation leaves active transitions unchanged");transition=0;
 homePool.SetState(true);ScriptMgr::Yield();homeFast.SetState(true);ScriptMgr::Yield();
 afterYield=[&]{homeFast.SetState(true);};run();check(launches==3&&homeFast.GetState(),"option changed during preparation blocks session launch");
 active=false;started=false;auto sample=Features::ReadSessionSnapshot();check(sample.players==0&&sample.hostIndex==-1&&playerReads==0,"diagnostics do not read player count outside active session");
 active=true;sample=Features::ReadSessionSnapshot();check(playerReads==0,"diagnostics wait for session to start");
 started=true;players=8;hostIndex=3;hosting=true;sample=Features::ReadSessionSnapshot();
 check(sample.players==8&&sample.hostIndex==3&&sample.hosting&&playerReads==1,"diagnostics capture native session values");
 check(homeFast.GetState()==sample.fastJoin&&sample.fastJoinReady,"diagnostics read options without changing them");
 int cancelBefore=cancellations;socialClub=false;home.Tick();socialClub=true;home.Tick();
 check(cancellations==cancelBefore+1,"opening Home cancels older menu requests exactly once");
 home.Tick();check(cancellations==cancelBefore+1,"held overlay does not repeatedly cancel newer menu requests");
 transition=1;socialClub=false;home.Tick();socialClub=true;home.Tick();
 check(cancellations==cancelBefore+1,"Home opened during an active transition preserves its legitimate menu target");transition=0;
 switching=true;socialClub=false;home.Tick();socialClub=true;home.Tick();
 check(cancellations==cancelBefore+1,"Home opened during a player switch also preserves the already-started transition");switching=false;
 homePool.SetState(true);homeFast.SetState(true);ScriptMgr::Yield();ScriptMgr::Yield();
 const auto joinsBefore=joinRequests;afterYield=[] {Network::CancelPendingJoinRequests();};Network::JoinNormalFriend(987654);
 check(joinRequests==joinsBefore,"friend preparation cannot start an old join after cancellation during callback restoration");
 homePool.SetState(true);ScriptMgr::Yield();const auto launchesBefore=launches;
 afterYield=[] {Network::CancelPendingJoinRequests();};run();
 check(launches==launchesBefore,"normal friend session creation also respects a newer request during preparation");
 const auto generationBefore=requestGeneration;cancelBefore=cancellations;Features::_CancelPendingJoin.Call();
 check(cancellations==cancelBefore+1&&requestGeneration!=generationBefore,"actual cancel-join command invalidates the pending request generation");
}
