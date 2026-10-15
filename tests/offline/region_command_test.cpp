#include <unordered_map>
#include <vector>
#include <optional>
#include <string_view>
#include <iostream>
#include <stdexcept>
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/BoolCommand.hpp"
#include "FriendsTestState.hpp"
#include "game/gta/Network.hpp"
#include "JoinRequestState.hpp"
namespace YimMenu {
Command::Command(std::string n,std::string l,std::string d,int):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){Commands::AddCommand(this);}
void Command::Call(){OnCall();}
void Command::MarkDirty(){}
IStateSerializer::IStateSerializer(const std::string& n):m_SerComponentName(n),m_IsDirty(false){}
Commands::Commands():IStateSerializer("analysis"){}
void Commands::SaveStateImpl(nlohmann::json&){}
void Commands::LoadStateImpl(nlohmann::json&){}
void Commands::AddBoolCommandImpl(BoolCommand*){}
void Commands::AddLoopedCommandImpl(LoopedCommand*){}
void Commands::AddCommandImpl(Command* c){m_Commands[c->GetHash()]=c;}
Command* Commands::GetCommandImpl(joaat_t h){auto it=m_Commands.find(h);return it==m_Commands.end()?nullptr:it->second;}
namespace Localization{const char* Text(const char* text){return text;}}
namespace Network{void JoinRockstarId(std::uint64_t){++FriendsTest::joinRequests;}void LaunchJoinType(JoinType){++FriendsTest::launches;}}
}
#include "core/commands/BoolCommand.cpp"
#include "core/commands/LoopedCommand.cpp"
#include "core/commands/ListCommand.cpp"
#include "game/features/network/CheaterPool.cpp"
#include "game/features/network/SpoofMatchmakingRegion.cpp"
#include "game/features/network/NormalFriendsSession.cpp"
#include "game/features/network/HomeSessionPreparation.cpp"
void check(bool ok,const char* s){if(!ok)throw std::runtime_error(s);std::cout<<"PASS "<<s<<'\n';}
int main(){
 using namespace YimMenu;using namespace Features;
 auto& pool=_CheaterPool;auto& spoof=_SpoofMatchmakingRegion;
 BoolCommand fast("fastjoin","","");
 auto drain=[](){while(!FriendsTest::jobs.empty())ScriptMgr::Yield();};
 const int original=Pointers.region;
 check(!pool.GetState()&&!spoof.GetState(),"both region overrides start disabled in fresh construction");
 check(Network::PrepareNormalFriendsSession()&&Pointers.region==original,"normal preparation with both overrides unused preserves original region");
 pool.SetState(true);drain();pool.Tick();
 _SpoofedRegion.SetState(3);spoof.SetState(true);drain();spoof.Tick();
 check(Pointers.region==3,"two actual production commands overwrite the same simulated region");
 _HomeSessionPreparation.Initialize();FriendsTest::socialClub=false;_HomeSessionPreparation.Tick();FriendsTest::socialClub=true;_HomeSessionPreparation.Tick();
 check(!pool.GetState()&&pool.IsReady()&&spoof.GetState(),"actual Home preparation leaves independent region override enabled");
 spoof.Tick();check(Pointers.region==3,"active region override writes selected region again after Home preparation");
 spoof.SetState(false);drain();
 check(!pool.GetState()&&!spoof.GetState()&&Pointers.region==original,"pool-first activation restores original after both commands are disabled");
 Pointers.region=original;spoof.SetState(true);drain();spoof.Tick();pool.SetState(true);drain();pool.Tick();
 check(Network::PrepareNormalFriendsSession()&&Pointers.region==3,"reverse activation restores the still-active override region during preparation");
 spoof.SetState(false);drain();
 check(Pointers.region==original,"reverse activation restores original region after both disabled: issue is order dependent");
 nlohmann::json enabled=true;static_cast<Command*>(&spoof)->LoadState(enabled);spoof.Initialize();spoof.Tick();
 check(spoof.GetState()&&Pointers.region==3,"saved enabled preference is applied despite fresh default disabled");
 spoof.SetState(false);drain();
 check(!Pointers.first.applied&&!Pointers.second.applied,"existing pool patches still restore after disabling pool");
}
