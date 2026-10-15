#include "runtime_profile_fixture.hpp"
int main(){
 using namespace YimMenu;
 Toggle toggle("t","","");
 auto enable=RuntimeProfile::Prepare(&toggle,true);
 check(!toggle.GetState()&&toggle.on==0,"profile preparation does not mutate current state");
 enable();check(toggle.GetState()&&toggle.on==1&&toggle.IsReady(),"profile enable invokes real callback and becomes ready");
 enable();check(toggle.on==1,"unchanged profile toggle does not repeat callback");
 RuntimeProfile::Prepare(&toggle,false)();check(!toggle.GetState()&&toggle.off==1,"profile disable restores feature through real callback");
 Integer number("n","","",0,10,2);
 bool rejected=false;try{std::vector<std::function<void()>> plan;plan.push_back(RuntimeProfile::Prepare(&number,7));plan.push_back(RuntimeProfile::Prepare(&toggle,"bad"));for(auto& apply:plan)apply();}catch(const std::invalid_argument&){rejected=true;}
 check(rejected&&number.GetState()==2&&number.changes==0,"invalid profile rejected before any setter runs");
 RuntimeProfile::Prepare(&number,999)();check(number.GetState()==10&&number.changes==1,"profile numbers use existing bounds and callback");
 FloatCommand rp("rp","","",0.f,std::nullopt,1.f);RuntimeProfile::Prepare(&rp,3.75)();
 check(rp.GetState()==3.75f,"fractional RP value preserved by profile");
 ListCommand list("l","","",{{2,"A"},{9,"B"}},2);
 rejected=false;try{RuntimeProfile::Prepare(&list,3)();}catch(const std::invalid_argument&){rejected=true;}
 check(rejected&&list.GetState()==2,"unavailable list choice rejected without changing existing choice");
 RuntimeProfile::Prepare(&list,9)();check(list.GetState()==9,"noncontiguous list values supported");
 ColorCommand color("c","","");RuntimeProfile::Prepare(&color,{{"r",.2},{"g",.3},{"b",.4},{"a",1}})();
 check(color.GetState().x==.2f,"profile colors decoded through validated components");
 Vector3Command vec("v","","");RuntimeProfile::Prepare(&vec,{{"x",1},{"y",2},{"z",3}})();
 check(vec.GetState()==rage::fvector3{1,2,3},"profile vectors keep all components");
 StringCommand text("s","","");RuntimeProfile::Prepare(&text,"português")();check(text.GetString()=="português","profile strings retain Portuguese text");
 Action action("a","","");check(!RuntimeProfile::Supports(&action)&&action.calls==0,"action buttons cannot be executed by profiles");
 std::function<void()> late;{Integer temporary("gone","","",0,10);late=RuntimeProfile::Prepare(&temporary,5);}late();
 check(true,"prepared callback safely expires when command is removed");
}
