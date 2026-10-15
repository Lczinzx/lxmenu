#pragma once
namespace YimMenu
{
    struct Player
    {
        int id = -1;
        bool valid = false;
        bool IsValid() const { return valid; }
        int GetId() const { return id; }
    };
}
