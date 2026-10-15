#pragma once
#include "FriendsTestState.hpp"
namespace YimMenu { enum class NotificationType {Info,Error};struct Notifications {
static void Show(const char*,const char*,NotificationType = NotificationType::Info){++FriendsTest::warnings;}
}; }
