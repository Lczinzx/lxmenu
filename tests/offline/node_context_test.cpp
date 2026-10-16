#include "NodeContextTest.hpp"
#include "game/backend/NodeHooks.cpp"
#include "game/hooks/Spoofing/WriteSyncTree.cpp"
using namespace YimMenu;
void Check(bool ok,const char* label){if(!ok)throw std::runtime_error(label);std::cout<<"PASS "<<label<<'\n';}
int main(){std::cout.setf(std::ios::unitbuf);try{
 CProjectBaseSyncDataNode node;rage::netObject outer{1},inner{2},prior{3};rage::datBitBuffer buffer;
 rage::netObject* observed=nullptr;int target=-1;
 auto observer=NodeHooks::AddHook(1,[&](auto* object,Player p){observed=object;target=p.id;return false;},[](auto*,Player,auto*){},true);
 observer->Enable();
 auto observe=[&]{NodeHooks::ShouldForceInScope(&node);};
 auto write=[&](rage::netObject* o,std::uint8_t p){return Hooks::Spoofing::WriteSyncTree(&node,4,5,o,&buffer,6,&outer,p,&inner);};
 int calls=0;
 NodeContextTest::original=[&](void* tree,int type,int flags,auto* o,auto* b,int unk,void* a,std::uint8_t p,void* z){
  ++calls;observe();Check(observed==o&&target==p,"original receives current object and recipient context");
  Check(tree==&node&&type==4&&flags==5&&b==&buffer&&unk==6&&a==&outer&&z==&inner,"all original arguments are preserved");
  if(o==&outer){Check(!write(&inner,9),"nested original return value is preserved");observe();Check(observed==&outer&&target==7,"nested write restores outer synchronization context");}
  return false;
 };
 Check(!write(&outer,7)&&calls==2,"outer original is called once and return value is preserved");
 observe();Check(observed==nullptr&&target==-1,"top-level write restores empty context");
 NodeHooks::SetSyncingObject(&prior);NodeHooks::SetSyncingPlayer(Player(std::uint8_t(11)));
 write(&inner,9);observe();Check(observed==&prior&&target==11,"preexisting context survives a write");
 NodeContextTest::original=[](auto...)->bool{throw std::runtime_error("fixture exception");};
 bool caught=false;try{write(&inner,9);}catch(const std::runtime_error&){caught=true;}
 observe();Check(caught&&observed==&prior&&target==11,"exception restores previous synchronization context");
 NodeHooks::SetSyncingObject(nullptr);NodeHooks::SetSyncingPlayer(nullptr);
 observer->Disable();
 std::cout<<"Synchronization fixture only; no live GTA connection tested.\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
