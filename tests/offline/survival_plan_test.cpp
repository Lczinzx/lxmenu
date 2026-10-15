#include "../../src/game/backend/SurvivalPlan.hpp"
#include <iostream>
#include <stdexcept>
#include <limits>

namespace Plan = YimMenu::SurvivalPlan;
void Check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}
Plan::Context Local()
{
    return {{7, 123, 200, 100, false}, true, 130, 10};
}
int main()
{
    using namespace Plan;
    const auto start = Clock::time_point{} + std::chrono::seconds(10);
    HealSettings heal;
    ArmorSettings armor;
    HealPlanner hp;
    ArmorPlanner ap;
    auto context = Local();
    Check(hp.Tick(context, heal, start) == 200, "instant heal uses the usable bar above 100 HP");
    Check(!hp.Tick(context, heal, start + std::chrono::milliseconds(249)), "failed instant writes are throttled by the interval");
    Check(hp.Tick(context, heal, start + std::chrono::milliseconds(250)) == 200, "instant retry becomes eligible at the exact interval");
    context.health = 200;
    Check(!hp.Tick(context, heal, start + std::chrono::milliseconds(251)), "observing the target completes a healing cycle");
    context.health = 130;
    Check(!hp.Tick(context, heal, start + std::chrono::milliseconds(1250)), "completed cycle respects the cooldown after confirmation");
    Check(hp.Tick(context, heal, start + std::chrono::milliseconds(1251)) == 200, "new cycle starts on the exact cooldown boundary");

    hp.Reset(); context = Local(); context.health = 136;
    Check(!hp.Tick(context, heal, start), "health above the trigger does not start a cycle");
    context.health = 135;
    Check(hp.Tick(context, heal, start) == 200, "health exactly on the trigger starts a cycle");
    hp.Reset(); context.identity.maxHealth = 175; context.health = 125;
    heal.trigger = 50; heal.target = 75;
    Check(hp.Tick(context, heal, start) == 157, "nonstandard maximum health uses rounded usable-bar percentages");
    hp.Reset(); heal.trigger = 80; heal.target = 20;
    Check(hp.Tick(context, heal, start) == 160, "health target is never below the trigger");

    hp.Reset(); context = Local(); heal = {}; heal.mode = HealMode::Progressive; heal.target = 50; heal.pointsPerTick = 7;
    Check(hp.Tick(context, heal, start) == 137, "progressive mode restores the configured HP per step");
    context.health = 137;
    Check(hp.Tick(context, heal, start + std::chrono::milliseconds(250)) == 144, "progressive cycle continues above its initial trigger");
    context.health = 148;
    Check(hp.Tick(context, heal, start + std::chrono::milliseconds(500)) == 150, "final progressive step stops at the target without overshoot");
    context.health = 151;
    Check(!hp.Tick(context, heal, start + std::chrono::milliseconds(750)), "external healing above target is never reduced");
    hp.Reset(); context = Local();
    Check(hp.Tick(context, heal, start) == 137, "reset discards the interrupted cycle and its timers");
    context.usable = false;
    Check(!hp.Tick(context, heal, start + std::chrono::milliseconds(1)), "invalid dead or transitioning context cancels progressive healing");
    context.usable = true; context.health = 140;
    Check(!hp.Tick(context, heal, start + std::chrono::milliseconds(250)), "interrupted cycle cannot continue above trigger after recovery");

    hp.Reset(); context = Local(); hp.Tick(context, heal, start);
    Check(!hp.Tick(context, heal, start - std::chrono::milliseconds(1)), "clock rollback skips the current healing tick");
    context.health = 140;
    Check(!hp.Tick(context, heal, start), "clock rollback cancels the old progressive cycle");
    context.health = 130; context.identity.ped = 8;
    Check(hp.Tick(context, heal, start) == 137, "new ped gets a new cycle without borrowing old cooldowns");
    context.identity.model = 456;
    Check(hp.Tick(context, heal, start) == 137, "model change also invalidates pending timing");
    context.identity.maxHealth = 175; context.health = 120;
    Check(hp.Tick(context, heal, start) == 127, "maximum health change replans against the new health bar");
    context.identity.online = true;
    Check(hp.Tick(context, heal, start) == 127, "session context change starts a separate cycle");

    bool invalidHealthRejected = true;
    for (const int health : {0, 1, 99, 100, 201, std::numeric_limits<int>::max()})
    {
        context = Local(); context.health = health; hp.Reset();
        invalidHealthRejected &= !hp.Tick(context, {}, start);
    }
    Check(invalidHealthRejected, "dead reserve and health above maximum never receive automatic healing");
    bool invalidMaxRejected = true;
    for (const int maximum : {0, 100, -1, MaximumSupportedHealth + 1, std::numeric_limits<int>::max()})
    {
        context = Local(); context.identity.maxHealth = maximum; hp.Reset();
        invalidMaxRejected &= !hp.Tick(context, {}, start);
    }
    Check(invalidMaxRejected, "invalid unsupported maxima cannot overflow or revive a ped");
    context = Local(); context.identity.maxHealth = MaximumSupportedHealth;
    hp.Reset();
    Check(hp.Tick(context, {}, start) == MaximumSupportedHealth, "largest supported health maximum is computed without integer overflow");
    context = Local(); hp.Reset(); heal.mode = static_cast<HealMode>(99);
    Check(!hp.Tick(context, heal, start), "unknown healing modes never produce a write");
    const auto normalized = Normalize(HealSettings{HealMode::Progressive, -1, -8, 999999, -1, 999999});
    Check(normalized.trigger == 1 && normalized.target == 1 && normalized.pointsPerTick == 1000
        && normalized.intervalMs == 50 && normalized.cooldownMs == 60000, "configuration normalization bounds arithmetic and timing inputs");

    context = Local();
    Check(ap.Tick(context, armor, start) == 100, "armor planner refills only toward its target");
    Check(!ap.Tick(context, armor, start + std::chrono::milliseconds(999)), "armor cooldown throttles refused as well as successful attempts");
    Check(ap.Tick(context, armor, start + std::chrono::milliseconds(1000)) == 100, "armor cooldown permits refill on its exact boundary");
    ap.Reset(); context.armor = 21;
    Check(!ap.Tick(context, armor, start), "armor above trigger is preserved");
    Check(ap.Tick(context, armor, start, true, true) == 100, "instant heal can request armor above trigger using the same cooldown");
    Check(!ap.Tick(context, armor, start, true, true), "linked heal and auto armor cannot duplicate a refill in the same tick");
    ap.Reset(); context.armor = 0; context.identity.maxArmor = 75; armor.trigger = 40; armor.target = 20;
    Check(ap.Tick(context, armor, start) == 30, "armor percentage respects maximum and effective target at least trigger");
    context.armor = 70; armor.target = 50; ap.Reset();
    Check(!ap.Tick(context, armor, start, true, true), "linked refill never reduces existing armor");
    ap.Reset(); context = Local();
    Check(!ap.Tick(context, {}, start, false) && ap.Tick(context, {}, start) == 100,
        "observing linked armor while no heal triggers does not consume cooldown");
    Check(!ap.Tick(context, {}, start - std::chrono::milliseconds(1)), "armor also skips backward clock ticks");
    context.identity.model++;
    Check(ap.Tick(context, {}, start) == 100, "armor model change invalidates previous cooldown");
    bool invalidArmorRejected = true;
    for (const int maximum : {0, -1, 101})
    {
        context = Local(); context.identity.maxArmor = maximum; ap.Reset();
        invalidArmorRejected &= !ap.Tick(context, {}, start);
    }
    Check(invalidArmorRejected, "unsupported armor maxima do not reach the native range");
    context = Local(); context.armor = 101; ap.Reset();
    Check(!ap.Tick(context, {}, start), "inconsistent existing armor cannot trigger a reducing write");

    context = Local(); const auto captured = context.identity;
    Check(MayApplyHealth(captured, context, 150) && MayApplyArmor(captured, context, 50), "fresh local identity accepts strictly increasing bounded values");
    context.health = 151; context.armor = 51;
    Check(!MayApplyHealth(captured, context, 150) && !MayApplyArmor(captured, context, 50), "fresh revalidation prevents reducing values changed after planning");
    context = Local(); context.identity.model++;
    Check(!MayApplyHealth(captured, context, 150) && !MayApplyArmor(captured, context, 50), "fresh identity change cancels both kinds of mutation");
    context = Local(); context.usable = false;
    Check(!MayApplyHealth(captured, context, 150) && !MayApplyArmor(captured, context, 50), "late transition death or control loss prevents dispatch");
}
