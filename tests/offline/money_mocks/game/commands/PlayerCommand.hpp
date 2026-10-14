#pragma once
#include "core/commands/Command.hpp"
namespace YimMenu {
namespace MoneyTest {inline bool valid=true,loaded=true,session=true;inline int calls=0,total=0,count=0;inline float x=0,y=0,z=0;}
struct MoneyTestPed {explicit operator bool(){return MoneyTest::loaded;} struct Position{float x,y,z;};Position GetPosition(){return {1,2,3};}};
struct Player {bool IsValid(){return MoneyTest::valid;}MoneyTestPed GetPed(){return {};}};
class PlayerCommand:public Command {
 protected:virtual void OnCall(Player)=0;void OnCall()override{}
 public:PlayerCommand(std::string n,std::string l,std::string d,int args=0,bool all=true):Command(n,l,d,args){}void Call(Player player){OnCall(player);}
};
}
