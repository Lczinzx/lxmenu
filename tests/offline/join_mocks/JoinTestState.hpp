#pragma once
#include <functional>
#include <vector>
#include <optional>
#include <string_view>
#include <utility>
#include "game/gta/Network.hpp"
#include "types/network/rlSessionByGamerHandleTaskResult.hpp"
#include "types/network/rlTaskStatus.hpp"
#include "types/socialclub/rlGetAvatarsContext.hpp"
namespace rage {struct scrNativeCallContext{int result=0;template<typename T>void SetReturnValue(T r){result=static_cast<int>(r);}};}
namespace YimMenu::JoinTest {
inline bool dispatch=true,globalAvailable=true,switching=false,joinSuccess=true,queryAvailable=true,querySuccess=true,asyncQuery=false;
inline int transition=0,clouds=0,originalCalls=0,joinCalls=0,warnings=0,yields=0,queryCalls=0;
inline std::uint64_t lastTarget=0;
inline Network::JoinType mode=Network::JoinType::SOLO;
inline std::function<void()> onDispatch,onYield,onJoin;
inline std::function<void(rage::scrNativeCallContext*)> handler;
struct Task{rage::rlSessionByGamerTaskResult* result;bool* success;rage::rlTaskStatus* status;};
inline std::vector<Task> tasks;
}
