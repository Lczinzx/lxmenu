#pragma once
#include <utility>

namespace YimMenu
{
    // Saved-player fetches run on cooperative game-script fibers. Do not hold a
    // mutex across Yield: keep ownership until the whole request leaves scope.
    class SavedPlayersFetchScope
    {
        bool& m_Flag;
        bool m_Owned;

    public:
        explicit SavedPlayersFetchScope(bool& flag) : m_Flag(flag), m_Owned(!std::exchange(flag, true)) {}
        ~SavedPlayersFetchScope() { if (m_Owned) m_Flag = false; }
        SavedPlayersFetchScope(const SavedPlayersFetchScope&) = delete;
        SavedPlayersFetchScope& operator=(const SavedPlayersFetchScope&) = delete;
        explicit operator bool() const { return m_Owned; }
    };
}
