#pragma once
#include "FriendsTestState.hpp"
namespace YimMenu { enum class NotificationType {Error};struct Notifications {
static void Show(const char*,const char*,NotificationType){++FriendsTest::warnings;}
}; }
