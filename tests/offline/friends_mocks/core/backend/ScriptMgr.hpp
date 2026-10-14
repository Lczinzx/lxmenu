#pragma once
#include "FriendsTestState.hpp"
namespace YimMenu { struct ScriptMgr {
static void Yield(){
 ++FriendsTest::yields;
 if(!FriendsTest::skipCallbacks && !FriendsTest::jobs.empty()){
 auto job=std::move(FriendsTest::jobs.back());FriendsTest::jobs.pop_back();job();
 }
 if(FriendsTest::transitionOnYield) FriendsTest::transition=1;
}
}; }
