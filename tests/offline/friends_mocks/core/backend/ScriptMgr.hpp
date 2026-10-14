#pragma once
#include "FriendsTestState.hpp"
namespace YimMenu { struct ScriptMgr {
static void Yield(){
 ++FriendsTest::yields;
 if(!FriendsTest::skipCallbacks && !FriendsTest::jobs.empty()){
 auto job=std::move(FriendsTest::jobs.front());FriendsTest::jobs.erase(FriendsTest::jobs.begin());job();
 }
 if(FriendsTest::transitionOnYield) FriendsTest::transition=1;
}
}; }
