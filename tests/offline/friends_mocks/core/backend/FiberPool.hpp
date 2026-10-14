#pragma once
#include "FriendsTestState.hpp"
namespace YimMenu { struct FiberPool {
static void Push(std::function<void()> job){ FriendsTest::jobs.push_back(std::move(job)); }
}; }
