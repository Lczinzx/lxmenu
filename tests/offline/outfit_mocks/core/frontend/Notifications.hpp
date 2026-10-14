#pragma once
#include <string>
namespace YimMenu {
enum class NotificationType {Error,Warning,Success};
struct Notifications { static void Show(std::string,std::string,NotificationType=NotificationType::Error){} };
}
