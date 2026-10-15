#pragma once
#include "JoinTestState.hpp"
namespace YimMenu {struct ScriptMgr{static void Yield(){
 ++JoinTest::yields;if(auto cb=std::exchange(JoinTest::onYield,{}))cb();
 for(auto task:JoinTest::tasks){task.status->m_Status=3;*task.success=JoinTest::querySuccess;}
 JoinTest::tasks.clear();
 if (JoinTest::avatarContext) {
  JoinTest::avatarContext->m_Status.m_Status = 3;
  auto* result = static_cast<rage::rlGetAvatarsResults*>(JoinTest::avatarContext->m_Result);
  result->m_NumResults = JoinTest::avatarsSuccess ? 1 : 0;
  result->m_Results[0].m_RockstarId = JoinTest::avatarRid;
  JoinTest::avatarContext = nullptr;
 }
}};}
