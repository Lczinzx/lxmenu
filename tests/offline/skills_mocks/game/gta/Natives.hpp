#pragma once
#include <map>
#include <cstdint>
namespace YimMenu::SkillsTest {
inline bool online=true,readable=true,accept=true;
inline int character=0;
inline std::map<std::uint32_t,int> writes;
}
namespace NETWORK {inline bool NETWORK_IS_SESSION_STARTED(){return YimMenu::SkillsTest::online;}}
namespace STATS {
inline bool STAT_GET_INT(std::uint32_t,int* value,int){*value=YimMenu::SkillsTest::character;return YimMenu::SkillsTest::readable;}
inline bool STAT_SET_INT(std::uint32_t hash,int value,bool){YimMenu::SkillsTest::writes[hash]=value;return YimMenu::SkillsTest::accept;}
}
