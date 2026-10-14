#include <iostream>
#include <limits>
#include <stdexcept>
#include "../../src/game/backend/MoneyPickupPlan.hpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;
 auto low=PlanMoneyPickups(1000,5);check(low&&low->total==1000&&low->count==5,"requested total and count preserved");
 auto high=PlanMoneyPickups(50000,1);check(high&&high->count==25,"count increases to respect per-pickup bound");
 check(!PlanMoneyPickups(0,5)&&!PlanMoneyPickups(-1,5)&&!PlanMoneyPickups(50001,5),"invalid totals rejected");
 check(!PlanMoneyPickups(1000,0)&&!PlanMoneyPickups(1000,26),"invalid counts rejected");
 int calls=0;
 check(RequestMoneyPickups(1000,5,1,2,3,[&](float x,float y,float z,int total,int count){++calls;check(x==1&&y==2&&z==4.5f&&total==1000&&count==5,"spawn receives position height and requested values");})&&calls==1,"one bounded native request per action");
 check(!RequestMoneyPickups(1000,5,0,0,std::numeric_limits<float>::quiet_NaN(),[&](auto...){++calls;})&&calls==1,"invalid coordinates do not spawn");
}
