#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace YimMenu::TeleportHistory
{
    struct Context
    {
        int ped = 0, entity = 0;
        std::uint32_t pedModel = 0, entityModel = 0;
        std::uint64_t epoch = 0;
        bool operator==(const Context&) const = default;
        bool Valid() const { return ped > 0 && entity > 0 && pedModel && entityModel; }
    };
    struct Point
    {
        float x = 0, y = 0, z = 0, heading = 0;
        bool operator==(const Point&) const = default;
        bool Valid() const
        {
            return std::isfinite(x) && std::isfinite(y) && std::isfinite(z) && std::isfinite(heading)
                && std::abs(x) <= 1000000.f && std::abs(y) <= 1000000.f && std::abs(z) <= 1000000.f;
        }
    };
    inline bool Near(const Point& a, const Point& b)
    {
        return a.Valid() && b.Valid() && std::abs(a.x-b.x) < 2.f
            && std::abs(a.y-b.y) < 2.f && std::abs(a.z-b.z) < 2.f;
    }
    struct Entry { Context context; Point origin, destination; };

    // Script-owned state; callers synchronize snapshots taken by the render thread.
    class History
    {
        std::array<Entry, 20> m_Entries{};
        std::size_t m_Size = 0;
        std::optional<Entry> m_Last;
    public:
        void Clear() { m_Size = 0; m_Last.reset(); }
        std::size_t Size() const { return m_Size; }
        bool HasState() const { return m_Last.has_value(); }
        void Match(const Context& context)
        {
            if (!context.Valid() || (m_Last && m_Last->context != context)) Clear();
        }
        bool Record(const Entry& entry)
        {
            if (!entry.context.Valid() || !entry.origin.Valid() || !entry.destination.Valid()) return false;
            Match(entry.context);
            if (Near(entry.origin, entry.destination)) return false;
            if (m_Size == m_Entries.size())
            {
                for (std::size_t i = 1; i < m_Size; ++i) m_Entries[i-1] = m_Entries[i];
                --m_Size;
            }
            m_Entries[m_Size++] = entry;
            m_Last = entry;
            return true;
        }
        std::optional<Point> UndoTarget(const Context& context)
        {
            Match(context);
            if (!m_Size) return std::nullopt;
            return m_Entries[m_Size-1].origin;
        }
        bool ConfirmUndo(const Context& context, const Point& observed)
        {
            const auto target = UndoTarget(context);
            if (!target || !Near(*target, observed)) return false;
            --m_Size;
            return true;
        }
        std::optional<Point> RepeatTarget(const Context& context)
        {
            Match(context);
            if (!m_Last) return std::nullopt;
            return m_Last->destination;
        }
    };
}
