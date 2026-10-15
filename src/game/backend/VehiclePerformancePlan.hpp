#pragma once
#include <cstdint>
#include <optional>

namespace YimMenu::VehiclePerformancePlan
{
    inline constexpr int MinimumTorquePercent = 20, MaximumTorquePercent = 180;
    struct Identity
    {
        int ped = 0, vehicle = 0;
        std::uint32_t pedModel = 0, vehicleModel = 0;
        bool operator==(const Identity&) const = default;
        bool Valid() const { return ped > 0 && vehicle > 0 && pedModel && vehicleModel; }
    };
    struct Context
    {
        Identity identity;
        bool available = false;
        bool transitioning = false;
        bool pedAlive = false, vehicleAlive = false;
        bool pedControl = false, vehicleControl = false;
        bool driver = false, supportedRoadModel = false, engineRunning = false, accelerating = false;
        bool Valid() const
        {
            return identity.Valid() && available && !transitioning && pedAlive && vehicleAlive
                && pedControl && vehicleControl && driver && supportedRoadModel && engineRunning;
        }
    };
    struct FrameRequest
    {
        Identity target;
        int torquePercent = 100;
        bool acceleratorOnly = true;
        float Multiplier() const { return static_cast<float>(torquePercent) / 100.0f; }
    };
    inline bool ValidPercent(int percent)
    {
        return percent >= MinimumTorquePercent && percent <= MaximumTorquePercent;
    }
    inline std::optional<FrameRequest> Plan(bool enabled, int percent, bool acceleratorOnly, const Context& current)
    {
        // 100% needs no native override. The per-frame effect expires by simply
        // not calling its native; no guessed backup/reset of persistent values.
        if (!enabled || !ValidPercent(percent) || percent == 100 || !current.Valid()
            || (acceleratorOnly && !current.accelerating)) return std::nullopt;
        return FrameRequest{current.identity, percent, acceleratorOnly};
    }
    inline bool MayApply(const FrameRequest& request, const Context& current)
    {
        return request.target.Valid() && request.target == current.identity
            && Plan(true, request.torquePercent, request.acceleratorOnly, current).has_value();
    }
}
