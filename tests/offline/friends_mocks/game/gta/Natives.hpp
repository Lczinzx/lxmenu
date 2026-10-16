#pragma once
#include "FriendsTestState.hpp"
namespace SCRIPT { inline int GET_NUMBER_OF_THREADS_RUNNING_THE_SCRIPT_WITH_THIS_HASH(unsigned){return YimMenu::FriendsTest::transition;} }
namespace STREAMING { inline bool IS_PLAYER_SWITCH_IN_PROGRESS(){return YimMenu::FriendsTest::switching;} }

namespace HUD { inline bool IS_SOCIAL_CLUB_ACTIVE(){return YimMenu::FriendsTest::socialClub;} }

namespace NETWORK {
inline bool NETWORK_IS_SESSION_ACTIVE(){return YimMenu::FriendsTest::active;}
inline bool NETWORK_IS_SESSION_STARTED(){return YimMenu::FriendsTest::started;}
inline bool NETWORK_IS_IN_TRANSITION(){return YimMenu::FriendsTest::transition!=0;}
inline bool NETWORK_IS_HOST(){return YimMenu::FriendsTest::hosting;}
inline int NETWORK_GET_NUM_CONNECTED_PLAYERS(){++YimMenu::FriendsTest::playerReads;return YimMenu::FriendsTest::players;}
inline int NETWORK_GET_HOST_PLAYER_INDEX(){return YimMenu::FriendsTest::hostIndex;}
inline bool NETWORK_IS_SIGNED_IN(){return true;}
inline bool NETWORK_IS_SIGNED_ONLINE(){return true;}
inline bool NETWORK_IS_CLOUD_AVAILABLE(){return true;}
inline bool NETWORK_HAS_VALID_ROS_CREDENTIALS(){return true;}
inline bool NETWORK_SHOULD_SHOW_STRICT_NAT_WARNING(){return false;}
inline bool NETWORK_IS_PLAYER_CONNECTED(int){return false;}
inline bool NETWORK_IS_CONNECTED_VIA_RELAY(int){return false;}
}
namespace PLAYER { inline int PLAYER_ID(){return 0;} }
