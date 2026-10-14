#pragma once
#include <cstdint>
namespace YimMenu {
namespace OutfitTest { inline int handle=1; inline std::uint32_t model=1234; }
struct TestPed { operator bool(){return OutfitTest::handle!=0;} int GetHandle(){return OutfitTest::handle;} std::uint32_t GetModel(){return OutfitTest::model;} };
struct Self { static TestPed GetPed(){return {};} };
}
