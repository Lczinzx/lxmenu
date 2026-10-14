#include <unordered_map>
#include <vector>
#include <algorithm>
#include <iostream>
#include <stdexcept>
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
struct Toggle:YimMenu::BoolCommand{
 using BoolCommand::BoolCommand;
 int enables=0,disables=0;bool observed=false;
 void OnEnable()override{++enables;observed=GetState();}
 void OnDisable()override{++disables;observed=GetState();}
 void Load(nlohmann::json value){LoadState(value);}
};
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 Toggle t("toggle","toggle","");
 check(t.IsReady(),"initial disabled command has no pending callback");
 t.SetState(true);check(t.GetState()&&t.observed&&t.IsReady()&&t.enables==1,"enable sees new state and becomes ready");
 t.SetState(true);check(t.IsReady()&&t.enables==1,"repeated enable does not stop looped feature");
 t.SetState(false);check(!t.observed&&t.IsReady()&&t.disables==1,"disable callback sees disabled state");
 t.SetState(false);check(t.IsReady()&&t.disables==1,"repeated disable has no extra callback");
 t.Load("bad");check(!t.GetState(),"invalid boolean configuration ignored");
 t.Load(true);check(t.GetState(),"valid saved boolean restored");
}
