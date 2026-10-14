#pragma once
#include <functional>
#include <vector>
namespace YimMenu::FriendsTest {
inline int transition=0, warnings=0, yields=0, launches=0, restores=0, joinRequests=0;
inline unsigned long long lastRid=0;
inline bool socialClub=false, switching=false, transitionOnYield=false, skipCallbacks=false, readyAtLaunch=false;
inline std::vector<std::function<void()>> jobs;
}

namespace YimMenu::FriendsTest { inline std::function<void()> afterYield;inline bool active=false,started=false,hosting=false;inline int players=0,hostIndex=-1,playerReads=0; }
