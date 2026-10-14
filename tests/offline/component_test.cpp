#include <iostream>
#include <stdexcept>
#include <limits>
#include <imgui.h>
#include "../../src/core/commands/Command.hpp"
namespace YimMenu {
Command::Command(std::string n,std::string l,std::string d,int):m_Name(n),m_Label(l),m_Description(d),m_Hash(Joaat(n)){}
void Command::MarkDirty(){}
}
#include "../../src/core/commands/Vector3Command.cpp"
#include "../../src/core/commands/ColorCommand.cpp"
struct Vector : YimMenu::Vector3Command {
using Vector3Command::Vector3Command;
rage::fvector3 seen{}; int changes=0;
void Load(nlohmann::json value){LoadState(value);}
void OnChange()override{seen=GetState();++changes;}
};
struct Color : YimMenu::ColorCommand {
using ColorCommand::ColorCommand;
ImVec4 seen{}; int changes=0;
void Load(nlohmann::json value){LoadState(value);}
void OnChange()override{seen=GetState();++changes;}
};
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 Vector v("v","","",{1,2,3});
 v.Load({{"x",4},{"y",5}});check(v.GetState()==rage::fvector3{1,2,3},"missing coordinate preserves entire vector");
 v.Load({{"x",4},{"y","bad"},{"z",6}});check(v.GetState()==rage::fvector3{1,2,3},"invalid coordinate type has no partial mutation");
 v.Load({{"x",4},{"y",5},{"z",1e100}});check(v.GetState()==rage::fvector3{1,2,3},"coordinate overflow rejected atomically");
 v.Load({{"x",-4.5},{"y",0},{"z",6}});check(v.GetState()==rage::fvector3{-4.5f,0,6},"valid negative fractional coordinates restored");
 v.SetState({7,8,9});check(v.seen==rage::fvector3{7,8,9}&&v.changes==1,"vector callback sees newly stored value");
 v.SetState({std::numeric_limits<float>::quiet_NaN(),0,0});v.SetState({0,std::numeric_limits<float>::infinity(),0});
 check(v.GetState()==rage::fvector3{7,8,9}&&v.changes==1,"nonfinite coordinate inputs have no callback");
 Color c("c","","",{.1f,.2f,.3f,1});
 c.Load({{"r",.9},{"g",.8},{"b",.7}});check(c.GetState().x==.1f&&c.GetState().w==1,"missing alpha preserves entire color");
 c.Load({{"r",.9},{"g",.8},{"b","bad"},{"a",1}});check(c.GetState().x==.1f,"invalid color type has no partial mutation");
 c.Load(nlohmann::json::array({1,2,3}));check(c.GetState().x==.1f,"wrong color array length rejected");
 c.Load(nlohmann::json::array({.4,.5,.6,1e100}));check(c.GetState().x==.1f,"overflowing color array rejected");
 c.Load(nlohmann::json::array({.4,.5,.6,.7}));check(c.GetState().x==.4f&&c.GetState().w==.7f,"legacy color array still loads");
 c.Load({{"r",.7},{"g",.6},{"b",.5},{"a",.4}});check(c.GetState().x==.7f&&c.GetState().w==.4f,"valid color object still loads");
 c.SetState({.8f,.7f,.6f,.5f});check(c.seen.x==.8f&&c.seen.w==.5f&&c.changes==1,"color callback sees newly stored value");
 c.SetState({0,0,0,std::numeric_limits<float>::infinity()});c.SetState(c.GetState());
 check(c.changes==1&&c.GetState().x==.8f,"invalid and unchanged colors do not enqueue callbacks");
}
