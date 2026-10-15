#include <iostream>
#include <stdexcept>
#include "../../src/game/backend/MatchmakingRegionState.hpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using State=YimMenu::MatchmakingRegionState;using Owner=State::Owner;
 State s;int region=1;
 s.End(Owner::CompatiblePool,region);s.Write(Owner::SelectedRegion,3,region);
 check(region==1,"inactive owners do not change original region");
 s.Begin(Owner::CompatiblePool,region);s.Write(Owner::CompatiblePool,0,region);s.Begin(Owner::CompatiblePool,region);s.End(Owner::CompatiblePool,region);
 check(region==1,"repeated begin does not recapture an overridden region");
 s.Begin(Owner::CompatiblePool,region);s.Write(Owner::CompatiblePool,0,region);s.Begin(Owner::SelectedRegion,region);s.End(Owner::CompatiblePool,region);
 check(region==1,"remaining owner without a tick preserves original region");
 s.Write(Owner::SelectedRegion,3,region);s.End(Owner::SelectedRegion,region);check(region==1,"last owner restores original even after first ended before its tick");
 region=6;s.Begin(Owner::SelectedRegion,region);s.Write(Owner::SelectedRegion,7,region);s.End(Owner::SelectedRegion,region);
 check(region==6,"new override lifetime captures current region rather than old lifetime");
 int cases=0;
 for(int original=0;original<9;++original)for(int selected=0;selected<9;++selected)
 for(int enableOrder=0;enableOrder<2;++enableOrder)for(int disableOrder=0;disableOrder<2;++disableOrder)for(int tickOrder=0;tickOrder<2;++tickOrder){
  State current;int value=original;Owner first=enableOrder?Owner::SelectedRegion:Owner::CompatiblePool;Owner second=enableOrder?Owner::CompatiblePool:Owner::SelectedRegion;
  current.Begin(first,value);current.Write(first,first==Owner::CompatiblePool?0:selected,value);current.Begin(second,value);
  Owner last=tickOrder?Owner::CompatiblePool:Owner::SelectedRegion;Owner before=tickOrder?Owner::SelectedRegion:Owner::CompatiblePool;
  current.Write(before,before==Owner::CompatiblePool?0:selected,value);current.Write(last,last==Owner::CompatiblePool?0:selected,value);
  if(value!=(last==Owner::CompatiblePool?0:selected))throw std::runtime_error("tick precedence changed");
  Owner removed=disableOrder?Owner::SelectedRegion:Owner::CompatiblePool;Owner remaining=disableOrder?Owner::CompatiblePool:Owner::SelectedRegion;
  current.End(removed,value);if(value!=(remaining==Owner::CompatiblePool?0:selected))throw std::runtime_error("active owner lost region");
  current.End(remaining,value);if(value!=original)throw std::runtime_error("original region not restored");++cases;
 }
 check(cases==648,"all 648 region, activation, tick and restoration combinations preserve active owner and original region");
}
