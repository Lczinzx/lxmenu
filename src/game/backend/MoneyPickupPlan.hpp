#pragma once
#include <algorithm>
#include <cmath>
#include <optional>

namespace YimMenu
{
    struct MoneyPickupPlan
    {
        int total;
        int count;
    };

    inline std::optional<MoneyPickupPlan> PlanMoneyPickups(int total, int count)
    {
        // Conservative bounds from the native documentation bundled with the base.
        // These are request bounds; the Online service may still refuse rewards.
        if (total < 1 || total > 50000 || count < 1 || count > 25) return std::nullopt;
        return MoneyPickupPlan{total, std::max(count, (total + 1999) / 2000)};
    }

    template<typename Spawn>
    bool RequestMoneyPickups(int total, int count, float x, float y, float z, Spawn spawn)
    {
        const auto plan = PlanMoneyPickups(total, count);
        if (!plan || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
        const float height = z + 1.5f;
        if (!std::isfinite(height)) return false;
        spawn(x, y, height, plan->total, plan->count);
        return true;
    }
}
