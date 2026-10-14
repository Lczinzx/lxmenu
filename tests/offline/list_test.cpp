#include <algorithm>
#include <ranges>
#include <vector>
#include <optional>
#include <iostream>
#include <stdexcept>
#include "../../src/core/commands/Command.hpp"
namespace YimMenu {
Command::Command(std::string n,std::string l,std::string d,int a):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){}
void Command::MarkDirty(){}
namespace Localization {const char* Text(const char* t){return t;}}
}
#include "../../src/core/commands/ListCommand.cpp"
struct List:YimMenu::ListCommand {
 using ListCommand::ListCommand;
 int observed=-1;
 void OnChange()override{observed=GetState();}
 void Load(nlohmann::json value){LoadState(value);}
};
void check(bool value,const char* name){if(!value)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 List l("selector","selector","",{{2,"First"},{9,"Second"}},2);
 l.SetState(9);check(l.GetState()==9&&l.observed==9,"non-contiguous values and callback ordering");
 l.SetState(3);check(l.GetState()==9,"unknown list value rejected");
 l.Load(2);check(l.GetState()==2,"valid saved choice restored");
 l.Load("bad");l.Load(1.5);l.Load(100);check(l.GetState()==2,"invalid saved choices ignored");
 l.SetList({{8,"Replacement"}});check(l.GetState()==8,"replacement list resets removed selection");
 l.SetList({});check(l.GetList().empty(),"empty dynamic list supported");
 l.SetList({{8,"Same"},{20,"Added"}});check(l.GetState()==8,"existing dynamic selection preserved");
}
