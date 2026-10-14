#include <chrono>
#include <algorithm>
#include <optional>
#include <iostream>
#include <stdexcept>
#include "../../src/core/commands/Command.hpp"
namespace YimMenu {
Command::Command(std::string n,std::string l,std::string d,int a):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){}
void Command::MarkDirty(){}
}
#include "../../src/core/commands/IntCommand.cpp"
#include "../../src/game/features/players/MoneyRain.cpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;using namespace YimMenu::MoneyTest;
 auto fire=[](){Features::_MoneyRain.Call(Player{});};
 session=false;fire();check(calls==0,"outside online session no pickup request");
 session=true;valid=false;fire();check(calls==0,"invalid target no pickup request");
 valid=true;loaded=false;fire();check(calls==0,"unloaded ped no pickup request");
 loaded=true;fire();check(calls==1&&total==1000&&count==5&&x==1&&y==2&&z==4.5f,"actual feature dispatches configured values above target");
 fire();check(calls==1,"rapid repeated action limited");
}
