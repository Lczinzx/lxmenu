#pragma once
#include "JoinTestState.hpp"
namespace YimMenu {enum class NotificationType{Error};struct Notifications{static void Show(const char*,const char*,NotificationType){++JoinTest::warnings;}};}
