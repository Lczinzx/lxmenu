#include <iostream>
#include <stdexcept>
#include <string>
#include "../../src/game/gta/AccountName.hpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using YimMenu::Network::CopyAccountName;
 char target[8]="before";
 const char source[]={'a','b','c','X'};
 check(CopyAccountName(target,std::string_view(source,3))&&std::string(target)=="abc"&&target[3]==0,"bounded view copies without reading suffix or requiring source terminator");
 check(CopyAccountName(target,"1234567")&&target[7]==0,"maximum fitting name terminated");
 check(!CopyAccountName(target,"12345678")&&std::string(target)=="1234567","oversized name rejected without truncating or changing target");
 check(!CopyAccountName(target,"")&&std::string(target)=="1234567","empty name rejected");
 check(!CopyAccountName(target,std::string_view("a\0b",3))&&std::string(target)=="1234567","embedded terminator rejected");
 check(CopyAccountName(target,"x")&&target[1]==0&&target[6]==0,"shorter subsequent name clears previous suffix");
}
