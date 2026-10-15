#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <utility>

namespace YimMenu::VehicleToolRequest
{
    using Clock = std::chrono::steady_clock;
    inline constexpr int MaxSeats = 64;
    inline constexpr int DoorCount = 6;
    inline constexpr int WindowCount = 4;
    inline constexpr auto MaxAge = std::chrono::seconds(2);

    struct Identity
    {
        int ped = 0;
        std::uint32_t pedModel = 0;
        int vehicle = 0;
        std::uint32_t vehicleModel = 0;

        bool Valid() const { return ped != 0 && pedModel != 0 && vehicle != 0 && vehicleModel != 0; }
        bool operator==(const Identity&) const = default;
    };

    enum class Action
    {
        Seat, OpenDoor, CloseDoor, LowerWindow, RaiseWindow,
        EngineOn, EngineOff, LightsAuto, LightsOn, LightsOff,
        InteriorOn, InteriorOff, Lock, Unlock, Clean, LowerRoof, RaiseRoof
    };

    struct Request
    {
        Identity target;
        Action action;
        int index = 0;
        Clock::time_point capturedAt;
    };

    struct Context
    {
        Identity identity;
        bool available = false;
        bool transitioning = false;
        bool pedControl = false;
        bool vehicleControl = false;
        bool driver = false;
        bool stationary = false;
        bool convertible = false;
        int roofState = -1;
        int seats = 0;
        std::array<bool, MaxSeats> freeSeats{}; // index = native seat + 1
        std::array<bool, DoorCount> doors{};
        std::array<bool, WindowCount> windows{};
    };

    enum class Rejection { None, Expired, Unavailable, Changed, Control, Driver, Index, UnavailablePart, Occupied, Moving, Roof, RoofBusy, UnknownAction };

    inline bool ValidSeat(int seat, int seats)
    {
        return seats >= 1 && seats <= MaxSeats && seat >= -1 && seat < seats - 1;
    }

    inline bool Fresh(Clock::time_point capturedAt, Clock::time_point now)
    {
        return now >= capturedAt && now - capturedAt <= MaxAge;
    }

    inline Rejection Validate(const Request& request, const Context& current, Clock::time_point now)
    {
        if (request.action < Action::Seat || request.action > Action::RaiseRoof) return Rejection::UnknownAction;
        if (!Fresh(request.capturedAt, now)) return Rejection::Expired;
        if (current.transitioning || !current.available || !current.identity.Valid()) return Rejection::Unavailable;
        if (!request.target.Valid() || request.target != current.identity) return Rejection::Changed;
        if (!current.pedControl || !current.vehicleControl) return Rejection::Control;
        if (request.action == Action::Seat)
        {
            if (!ValidSeat(request.index, current.seats)) return Rejection::Index;
            if (!current.freeSeats[request.index + 1]) return Rejection::Occupied;
            return current.stationary ? Rejection::None : Rejection::Moving;
        }
        if (!current.driver) return Rejection::Driver;
        switch (request.action)
        {
        case Action::OpenDoor:
        case Action::CloseDoor:
            if (request.index < 0 || request.index >= DoorCount) return Rejection::Index;
            return current.doors[request.index] ? Rejection::None : Rejection::UnavailablePart;
        case Action::LowerWindow:
        case Action::RaiseWindow:
            if (request.index < 0 || request.index >= WindowCount) return Rejection::Index;
            return current.windows[request.index] ? Rejection::None : Rejection::UnavailablePart;
        case Action::LowerRoof:
        case Action::RaiseRoof:
            if (!current.convertible) return Rejection::Roof;
            if (current.roofState != 0 && current.roofState != 2) return Rejection::RoofBusy;
            return current.stationary ? Rejection::None : Rejection::Moving;
        default:
            return Rejection::None;
        }
    }

    // Production uses this gate immediately before native dispatch, without a
    // yield between the live context read and the action. Tests exercise this
    // same boundary, including refusal to invoke the action on stale targets.
    template<typename Apply>
    Rejection Execute(const Request& request, const Context& current, Clock::time_point now, Apply&& apply)
    {
        const auto rejection = Validate(request, current, now);
        if (rejection == Rejection::None) std::forward<Apply>(apply)(request);
        return rejection;
    }
}
