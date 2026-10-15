#include "runtime_profile_fixture.hpp"
struct Parent:YimMenu::ListCommand{
 YimMenu::ListCommand& child;int updates=0;
 Parent(std::string name,YimMenu::ListCommand& c):ListCommand(name,"","",{{0,"A"},{1,"B"}},0),child(c){}
 void OnChange()override{++updates;child.SetList({{0,"X"},{1,"Y"}});child.SetState(0);}
};
void drain(){while(!YimMenu::FiberPool::jobs.empty())YimMenu::FiberPool::RunNext();}
int main(){
 using namespace YimMenu;
 ListCommand child("diamondcasinoheistvehicle","","",{{0,"X"},{1,"Y"}},0);
 Parent parent("diamondcasinoheistdriver",child);
 child.SetState(1);parent.SetState(1);drain();
 check(child.GetState()==0,"previous deferred ordering reproduced: parent callback erased saved child");
 parent.SetState(0);drain();
 RuntimeProfile::Apply({&child,&parent},{{"diamondcasinoheistvehicle",1},{"diamondcasinoheistdriver",1}});
 check(child.GetState()==1&&parent.GetState()==1,"profile applies controlling selectors before dependent choices");
 drain();check(child.GetState()==1,"later LIFO callbacks cannot erase restored dependent choice");
 Toggle toggle("enabled","","");
 RuntimeProfile::Apply({&toggle},{{"enabled",true}});
 check(toggle.GetState()&&toggle.on==0&&!toggle.IsReady(),"profile keeps normal asynchronous boolean lifecycle");
 drain();check(toggle.on==1&&toggle.IsReady(),"boolean activation completes through existing worker");
 bool failed=false;try{RuntimeProfile::Apply({&parent,&toggle},{{"diamondcasinoheistdriver",0},{"enabled","bad"}});}catch(const std::invalid_argument&){failed=true;}
 check(failed&&parent.GetState()==1&&toggle.GetState(),"entire profile validation precedes parent mutations");
}
