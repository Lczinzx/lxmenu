#include "../../src/game/backend/VehiclePerformancePlan.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace Plan = YimMenu::VehiclePerformancePlan;
void Check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}
Plan::Context Local()
{
    Plan::Context context;
    context.identity = {7, 10, 123, 456};
    context.available = context.pedAlive = context.vehicleAlive = context.pedControl = context.vehicleControl = true;
    context.driver = context.supportedRoadModel = context.engineRunning = context.accelerating = true;
    return context;
}
int main()
{
    auto current = Local();
    Check(!Plan::Plan(false, 180, false, current), "disabled feature does not plan a native override");
    Check(!Plan::Plan(true, 100, false, current), "neutral torque requires no override or guessed restoration");
    const auto request = Plan::Plan(true, 180, true, current);
    Check(request && request->target == current.identity && request->torquePercent == 180 && request->acceleratorOnly,
        "frame request captures the complete local identity and chosen values");
    Check(request && std::abs(request->Multiplier() - 1.8f) < 0.00001f,
        "percentage conversion follows the documented 1.0 normal torque multiplier");
    Check(Plan::Plan(true, 20, false, current)->Multiplier() == 0.2f,
        "minimum torque stays at the documented positive script range");
    bool invalidRejected = true;
    for (const int percent : {std::numeric_limits<int>::min(), -1, 0, 19, 181, 1000, std::numeric_limits<int>::max()})
        invalidRejected &= !Plan::Plan(true, percent, false, current);
    Check(invalidRejected, "negative zero and out of range torque cannot reach native dispatch");

    bool invalidContextsRejected = true;
    for (const auto flag : {&Plan::Context::available, &Plan::Context::pedAlive, &Plan::Context::vehicleAlive,
        &Plan::Context::pedControl, &Plan::Context::vehicleControl, &Plan::Context::driver,
        &Plan::Context::supportedRoadModel, &Plan::Context::engineRunning})
    {
        auto changed = current; changed.*flag = false;
        invalidContextsRejected &= !Plan::Plan(true, 180, false, changed) && !Plan::MayApply(*request, changed);
    }
    Check(invalidContextsRejected, "unavailable dead uncontrolled passenger unsupported or stopped-engine contexts are refused");
    current.transitioning = true;
    Check(!Plan::Plan(true, 180, false, current) && !Plan::MayApply(*request, current), "transitions cancel planning and late dispatch");
    current = Local(); current.accelerating = false;
    Check(!Plan::Plan(true, 180, true, current), "accelerator-only mode skips frames without accelerator input");
    const auto unrestricted = Plan::Plan(true, 180, false, current);
    Check(unrestricted && Plan::MayApply(*unrestricted, current), "optional unrestricted mode still plans only a validated local vehicle");
    Check(!Plan::MayApply(*request, current), "late accelerator release cancels an accelerator-only request");

    current = Local(); current.identity.ped++;
    Check(!Plan::MayApply(*request, current), "ped replacement never retargets a captured frame request");
    current = Local(); current.identity.pedModel++;
    Check(!Plan::MayApply(*request, current), "ped model replacement cancels a captured request");
    current = Local(); current.identity.vehicle++;
    Check(!Plan::MayApply(*request, current), "vehicle replacement never changes the request target");
    current = Local(); current.identity.vehicleModel++;
    Check(!Plan::MayApply(*request, current), "vehicle model replacement cancels a captured request");
    bool emptyIdentitiesRejected = true;
    for (int field = 0; field < 4; ++field)
    {
        auto changed = Local();
        if (field == 0) changed.identity.ped = 0;
        if (field == 1) changed.identity.vehicle = 0;
        if (field == 2) changed.identity.pedModel = 0;
        if (field == 3) changed.identity.vehicleModel = 0;
        emptyIdentitiesRejected &= !Plan::Plan(true, 180, false, changed) && !Plan::MayApply(*request, changed);
    }
    Check(emptyIdentitiesRejected, "every identity handle and model is required");
    auto invalidRequest = *request; invalidRequest.torquePercent = 999;
    Check(!Plan::MayApply(invalidRequest, Local()), "late invalid value cannot bypass the dispatch gate");
    invalidRequest = *request; invalidRequest.target = {};
    Check(!Plan::MayApply(invalidRequest, Local()), "empty captured identity cannot acquire a new target");

    current = Local();
    Check(Plan::MayApply(*request, current), "same-frame fresh local context accepts the captured effect");
    current.driver = false;
    Check(!Plan::Plan(true, 180, false, current), "leaving the driver seat stops effects without a mutation on the old vehicle");
    current = Local(); current.identity.vehicle = 11;
    const auto nextFrame = Plan::Plan(true, 80, false, current);
    Check(nextFrame && nextFrame->target.vehicle == 11 && nextFrame->torquePercent == 80
        && request->target.vehicle == 10 && request->torquePercent == 180,
        "successive frame plans do not retain or overwrite the previous vehicle request");
}
