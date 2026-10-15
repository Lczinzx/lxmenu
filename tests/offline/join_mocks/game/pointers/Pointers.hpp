#pragma once
#include "JoinTestState.hpp"
namespace YimMenu {
struct JoinPointers{
 void* session=nullptr;void** NetworkSession=&session;
 bool JoinSessionByInfo(void*,rage::rlSessionInfo* info,int,int,void*,int){++JoinTest::joinCalls;JoinTest::lastTarget=info->m_SessionId;if(auto cb=std::exchange(JoinTest::onJoin,{}))cb();return JoinTest::joinSuccess;}
 static bool Query(int,rage::rlGamerHandle* handle,int,rage::rlSessionByGamerTaskResult* result,int,bool* success,rage::rlTaskStatus* status){
  ++JoinTest::queryCalls;if(!JoinTest::queryAvailable)return false;
  result->m_SessionInfo.m_SessionId=handle->m_RockstarId;
  if(JoinTest::asyncQuery){status->m_Status=1;JoinTest::tasks.push_back({result,success,status});}
  else{status->m_Status=3;*success=JoinTest::querySuccess;}
  return true;
 }
 decltype(&Query) GetSessionByGamerHandle=&Query;
 static bool Avatars(rage::rlGetAvatarsContext* context,rage::rlGetAvatarsPlayerList*){
  ++JoinTest::avatarCalls;
  if(!JoinTest::avatarsAvailable) return false;
  if(JoinTest::avatarsAsync) {context->m_Status.m_Status=1;JoinTest::avatarContext=context;}
  else {
   context->m_Status.m_Status=3;
   auto* results=static_cast<rage::rlGetAvatarsResults*>(context->m_Result);
   results->m_NumResults=JoinTest::avatarsSuccess?1:0;
   results->m_Results[0].m_RockstarId=JoinTest::avatarRid;
  }
  return true;
 }
 decltype(&Avatars) GetAvatars=&Avatars;
};
inline JoinPointers Pointers;
}
