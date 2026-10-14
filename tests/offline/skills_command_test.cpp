#include <iostream>
#include <stdexcept>
#include "../../src/core/commands/Command.hpp"
namespace YimMenu {
Command::Command(std::string n,std::string l,std::string d,int a):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){}
void Command::Call(){OnCall();}
void Command::MarkDirty(){}
}
#include "../../src/game/features/self/MaxSkills.cpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;using namespace YimMenu::SkillsTest;
 auto all=[](){Features::_AllSkills.Call();};
 online=false;all();check(writes.empty(),"outside online no stat changes");
 online=true;OutfitTest::handle=0;all();check(writes.empty(),"absent ped no stat changes");
 OutfitTest::handle=1;readable=false;all();check(writes.empty(),"failed character read no stat changes");
 readable=true;character=2;all();check(writes.empty(),"invalid character no stat changes");
 character=0;all();check(writes.size()==7&&writes.at(Joaat("MP0_SCRIPT_INCREASE_SHO"))==100,"actual all-skills command writes correct character");
 writes.clear();character=1;Features::_Strength.Call();check(writes.size()==1&&writes.at(Joaat("MP1_SCRIPT_INCREASE_STRN"))==100,"actual individual command targets current character");
}
