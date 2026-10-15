#pragma once
#include "JoinTestState.hpp"
namespace YimMenu {struct ScriptMgr{static void Yield(){
 ++JoinTest::yields;if(auto cb=std::exchange(JoinTest::onYield,{}))cb();
 for(auto task:JoinTest::tasks){task.status->m_Status=3;*task.success=JoinTest::querySuccess;}
 JoinTest::tasks.clear();
}};}
