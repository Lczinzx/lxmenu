#pragma once
#include <string>
#include <utility>
#include <vector>

namespace YimMenu::VisionTest
{
    inline bool night = false, thermal = false, hudVisible = true, radarVisible = true;
    inline bool mixedVision = false;
    inline int nightReads = 0, thermalReads = 0;
    inline std::vector<std::pair<std::string, bool>> writes;
    inline void Record(const char* name, bool value)
    {
        writes.emplace_back(name, value);
        if (night && thermal) mixedVision = true;
    }
}
namespace GRAPHICS
{
    inline bool GET_USINGNIGHTVISION() { ++YimMenu::VisionTest::nightReads; return YimMenu::VisionTest::night; }
    inline bool GET_USINGSEETHROUGH() { ++YimMenu::VisionTest::thermalReads; return YimMenu::VisionTest::thermal; }
    inline void SET_NIGHTVISION(bool value) { YimMenu::VisionTest::night = value; YimMenu::VisionTest::Record("night", value); }
    inline void SET_SEETHROUGH(bool value) { YimMenu::VisionTest::thermal = value; YimMenu::VisionTest::Record("thermal", value); }
}
namespace HUD
{
    inline bool IS_HUD_HIDDEN() { return !YimMenu::VisionTest::hudVisible; }
    inline bool IS_RADAR_HIDDEN() { return !YimMenu::VisionTest::radarVisible; }
    inline void DISPLAY_HUD(bool value) { YimMenu::VisionTest::hudVisible = value; YimMenu::VisionTest::Record("hud", value); }
    inline void DISPLAY_RADAR(bool value) { YimMenu::VisionTest::radarVisible = value; YimMenu::VisionTest::Record("radar", value); }
}
