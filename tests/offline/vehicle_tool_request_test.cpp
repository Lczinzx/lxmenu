#include "../../src/game/backend/VehicleToolRequest.hpp"
#include <iostream>
#include <stdexcept>

namespace Tools = YimMenu::VehicleToolRequest;
void check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}

Tools::Context LocalVehicle()
{
    Tools::Context context;
    context.identity = {7, 17, 8, 18};
    context.available = context.pedControl = context.vehicleControl = context.driver = context.stationary = true;
    context.seats = 4;
    context.freeSeats.fill(true);
    context.doors.fill(true);
    context.windows.fill(true);
    return context;
}

int main()
{
    using namespace Tools;
    const auto now = Clock::time_point{} + std::chrono::seconds(10);
    const auto target = LocalVehicle().identity;
    Request request{target, Action::EngineOff, 0, now};
    auto current = LocalVehicle();
    int applied = 0;
    auto execute = [&] {
        return Execute(request, current, now, [&](const Request& action) {
            ++applied;
            check(action.target == target && action.action == request.action && action.index == request.index,
                "dispatch receives the captured target action and index unchanged");
        });
    };
    check(execute() == Rejection::None && applied == 1, "local controlled driver can use a vehicle action");
    applied = 0;
    current.transitioning = true;
    check(execute() == Rejection::Unavailable && applied == 0, "session transition suppresses dispatch");
    current = LocalVehicle(); current.available = false;
    check(execute() == Rejection::Unavailable && applied == 0, "lost dead or exiting character cannot dispatch");
    current = LocalVehicle(); current.identity.ped = 0;
    check(execute() == Rejection::Unavailable && applied == 0, "invalid current identity is rejected");
    current = LocalVehicle(); current.identity.pedModel++;
    check(execute() == Rejection::Changed && applied == 0, "same ped handle with changed model is rejected");
    current = LocalVehicle(); current.identity.ped++;
    check(execute() == Rejection::Changed && applied == 0, "character replacement is rejected");
    current = LocalVehicle(); current.identity.vehicle++;
    check(execute() == Rejection::Changed && applied == 0, "vehicle switch never retargets queued action");
    current = LocalVehicle(); current.identity.vehicleModel++;
    check(execute() == Rejection::Changed && applied == 0, "vehicle handle with changed model is rejected");
    current = LocalVehicle(); request.target.vehicleModel = 0;
    check(execute() == Rejection::Changed && applied == 0, "missing captured model cannot bind a target");
    request.target = target; current.pedControl = false;
    check(execute() == Rejection::Control && applied == 0, "local character control is required");
    current = LocalVehicle(); current.vehicleControl = false;
    check(execute() == Rejection::Control && applied == 0, "vehicle control cannot be taken from another owner");
    current = LocalVehicle(); current.driver = false;
    check(execute() == Rejection::Driver && applied == 0, "passenger cannot change vehicle engine or body");
    current = LocalVehicle(); request.capturedAt = now - MaxAge - std::chrono::milliseconds(1);
    check(execute() == Rejection::Expired && applied == 0, "backlogged snapshot expires without native dispatch");
    request.capturedAt = now + std::chrono::milliseconds(1);
    check(execute() == Rejection::Expired && applied == 0, "future snapshot does not pass freshness check");
    request.capturedAt = now - MaxAge;
    check(Validate(request, current, now) == Rejection::None, "two second freshness boundary is inclusive");
    request.capturedAt = now;

    check(ValidSeat(-1, 1) && !ValidSeat(0, 1) && ValidSeat(2, 4) && !ValidSeat(3, 4), "seat bounds include driver and exclude capacity sentinel");
    check(!ValidSeat(-2, 4) && !ValidSeat(-1, 0) && !ValidSeat(-1, MaxSeats + 1)
        && ValidSeat(MaxSeats - 2, MaxSeats), "invalid native capacities and any-seat sentinel rejected");
    request.action = Action::Seat; current.driver = false;
    check(Validate(request, current, now) == Rejection::None, "controlled passenger may change only their own seat");
    current.freeSeats[request.index + 1] = false;
    check(execute() == Rejection::Occupied && applied == 0, "occupied or task-reserved seat is never replaced");
    current = LocalVehicle(); current.stationary = false;
    check(execute() == Rejection::Moving && applied == 0, "seat teleport is refused in a moving or airborne vehicle");
    current = LocalVehicle(); request.index = -2;
    check(execute() == Rejection::Index && applied == 0, "negative seat sentinel cannot request arbitrary seat");
    request.index = 3;
    check(execute() == Rejection::Index && applied == 0, "first seat beyond capacity cannot dispatch");

    request.action = Action::OpenDoor; request.index = -1;
    check(execute() == Rejection::Index && applied == 0, "negative door index rejected");
    request.index = DoorCount;
    check(execute() == Rejection::Index && applied == 0, "door array boundary rejected before lookup");
    request.index = 4; current.doors[4] = false;
    check(execute() == Rejection::UnavailablePart && applied == 0, "absent damaged or busy hood is not mutated");
    current = LocalVehicle(); request.action = Action::RaiseWindow; request.index = WindowCount;
    check(execute() == Rejection::Index && applied == 0, "unsupported window indices cannot reach native dispatch");
    request.index = 0; current.windows[0] = false;
    check(execute() == Rejection::UnavailablePart && applied == 0, "missing or broken window is not rolled");

    current = LocalVehicle(); request.action = Action::LowerRoof;
    check(execute() == Rejection::Roof && applied == 0, "fixed roofs are refused");
    current.convertible = true; current.roofState = 1;
    check(execute() == Rejection::RoofBusy && applied == 0, "moving roof cannot receive conflicting command");
    current.roofState = 4;
    check(execute() == Rejection::RoofBusy && applied == 0, "closing boot phase remains busy");
    current.roofState = 5;
    check(execute() == Rejection::RoofBusy && applied == 0, "stuck roof is refused");
    current.roofState = 0; current.stationary = false;
    check(execute() == Rejection::Moving && applied == 0, "convertible command requires stationary ground contact");
    current.stationary = true; current.roofState = 2;
    check(Validate(request, current, now) == Rejection::None, "idle open convertible roof accepts command");

    request.action = static_cast<Action>(999);
    check(execute() == Rejection::UnknownAction && applied == 0, "unknown action never invokes dispatcher");
    current = LocalVehicle();
    bool all = true;
    for (int action = static_cast<int>(Action::EngineOn); action <= static_cast<int>(Action::Clean); ++action)
    {
        request.action = static_cast<Action>(action);
        all &= Validate(request, current, now) == Rejection::None;
        current.driver = false;
        all &= Validate(request, current, now) == Rejection::Driver;
        current.driver = true;
    }
    check(all, "all non-seat utility actions consistently enforce driver ownership context");
}
