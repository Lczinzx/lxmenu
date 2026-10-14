#include <map>
#include <iostream>
#include <stdexcept>
#include "../../src/game/backend/CharacterSkills.hpp"
void check(bool ok,const char* name){if(!ok)throw std::runtime_error(name);std::cout<<"PASS "<<name<<'\n';}
int main(){
 using namespace YimMenu;std::map<std::string,int> writes;
 auto write=[&](const std::string& key,int value){writes[key]=value;return true;};
 auto all=MaximizeCharacterSkills(0,-1,write);
 check(all&&all->attempted==7&&all->accepted==7&&writes.size()==7,"all seven skills requested once");
 check(writes.at("MP0_SCRIPT_INCREASE_STAM")==100&&writes.at("MP0_SCRIPT_INCREASE_STRN")==100&&writes.at("MP0_SCRIPT_INCREASE_LUNG")==100&&writes.at("MP0_SCRIPT_INCREASE_DRIV")==100&&writes.at("MP0_SCRIPT_INCREASE_FLY")==100&&writes.at("MP0_SCRIPT_INCREASE_SHO")==100&&writes.at("MP0_SCRIPT_INCREASE_STL")==100,"exact attribute keys and maximum values");
 writes.clear();MaximizeCharacterSkills(1,5,write);
 check(writes.size()==1&&writes.at("MP1_SCRIPT_INCREASE_SHO")==100,"single skill targets second character only");
 writes.clear();check(!MaximizeCharacterSkills(-1,-1,write)&&!MaximizeCharacterSkills(2,-1,write)&&writes.empty(),"invalid character has no writes");
 check(!MaximizeCharacterSkills(0,7,write)&&!MaximizeCharacterSkills(0,-2,write)&&writes.empty(),"invalid skill has no writes");
 auto partial=MaximizeCharacterSkills(0,-1,[](const std::string& key,int){return key.ends_with("STAM");});
 check(partial&&partial->attempted==7&&partial->accepted==1,"partial native failures reported accurately");
}
