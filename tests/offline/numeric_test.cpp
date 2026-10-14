#include <optional>
#include <cmath>
#include <limits>
#include <iostream>
#include <stdexcept>
#include "../../src/core/commands/Command.hpp"
namespace YimMenu {
Command::Command(std::string name,std::string label,std::string description,int args):m_Name(name),m_Label(label),m_Description(description),m_Hash(Joaat(name)){}
void Command::MarkDirty(){}
}
#include "../../src/core/commands/IntCommand.cpp"
#include "../../src/core/commands/FloatCommand.cpp"
struct Integer:YimMenu::IntCommand {using IntCommand::IntCommand;void Load(nlohmann::json value){LoadState(value);}int seen=-1;void OnChange()override{seen=GetState();}};
struct Decimal:YimMenu::FloatCommand {using FloatCommand::FloatCommand;void Load(nlohmann::json value){LoadState(value);}float seen=-1;void OnChange()override{seen=GetState();}};
void require(bool b,const char* name){if(!b)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 Integer n("n","n","",0,5,99);require(n.GetState()==5,"integer default clamped");
 n.SetState(-100);require(n.GetState()==0&&n.seen==0,"input bounded before callback");
 n.SetState(100);require(n.GetState()==5,"integer upper bound");
 n.Load(nlohmann::json(999999999999ULL));require(n.GetState()==5,"large persisted integer bounded");
 n.Load(nlohmann::json("bad"));require(n.GetState()==5,"invalid persisted integer ignored");
 Integer unbounded("u","u","");unbounded.Load(nlohmann::json(1e100));require(unbounded.GetState()==std::numeric_limits<int>::max(),"integer conversion does not wrap");
 Decimal f("f","f","",0.0f,10.0f,1.0f);f.SetState(2.5f);require(f.GetState()==2.5f&&f.seen==2.5f,"fractional value reaches callback");
 f.SetState(-1.0f);require(f.GetState()==0,"float minimum enforced");f.SetState(999);require(f.GetState()==10,"float maximum enforced");
 f.SetState(std::numeric_limits<float>::quiet_NaN());f.SetState(std::numeric_limits<float>::infinity());require(f.GetState()==10,"NaN and infinity rejected");
 f.Load(nlohmann::json(1e100));require(f.GetState()==10,"float overflow in configuration rejected");
 Decimal rp("rpmultiplierinput","RP","",0.0f,std::nullopt,1.0f);rp.SetState(3.75f);require(rp.GetState()==3.75f,"RP input retains fractions");rp.SetState(-2);require(rp.GetState()==0,"RP input cannot persist negative values");
}
