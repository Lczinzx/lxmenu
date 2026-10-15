#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <optional>

namespace YimMenu::SurvivalPlan
{
    using Clock = std::chrono::steady_clock;
    // Vanilla ped health has a 100 HP injured reserve below the usable bar.
    // Unsupported models/maxima are skipped instead of guessing or reviving.
    inline constexpr int HealthReserve = 100;
    inline constexpr int MaximumSupportedHealth = 1000000;
    struct Identity
    {
        int ped = 0;
        std::uint32_t model = 0;
        int maxHealth = 0, maxArmor = 0;
        bool online = false;
        bool operator==(const Identity&) const = default;
        bool Valid() const
        {
            return ped > 0 && model != 0 && maxHealth > HealthReserve && maxHealth <= MaximumSupportedHealth
                && maxArmor >= 0 && maxArmor <= 100;
        }
    };
    struct Context
    {
        Identity identity;
        bool usable = false;
        int health = 0, armor = 0;
        bool Valid() const { return usable && identity.Valid() && health > HealthReserve && health <= identity.maxHealth; }
    };
    enum class HealMode { Instant, Progressive };
    struct HealSettings
    {
        HealMode mode = HealMode::Instant;
        int trigger = 35, target = 100, pointsPerTick = 5, intervalMs = 250, cooldownMs = 1000;
    };
    struct ArmorSettings { int trigger = 20, target = 100, cooldownMs = 1000; };
    inline HealSettings Normalize(HealSettings settings)
    {
        settings.trigger = std::clamp(settings.trigger, 1, 100);
        settings.target = std::max(settings.trigger, std::clamp(settings.target, 1, 100));
        settings.pointsPerTick = std::clamp(settings.pointsPerTick, 1, 1000);
        settings.intervalMs = std::clamp(settings.intervalMs, 50, 60000);
        settings.cooldownMs = std::clamp(settings.cooldownMs, 0, 60000);
        return settings;
    }
    inline ArmorSettings Normalize(ArmorSettings settings)
    {
        settings.trigger = std::clamp(settings.trigger, 0, 100);
        settings.target = std::max(settings.trigger, std::clamp(settings.target, 1, 100));
        settings.cooldownMs = std::clamp(settings.cooldownMs, 50, 60000);
        return settings;
    }
    inline int PercentFloor(int maximum, int percent)
    {
        return static_cast<int>(static_cast<std::int64_t>(maximum) * percent / 100);
    }
    inline int PercentCeil(int maximum, int percent)
    {
        return static_cast<int>((static_cast<std::int64_t>(maximum) * percent + 99) / 100);
    }
    inline bool Due(const std::optional<Clock::time_point>& previous, Clock::time_point now, int delayMs)
    {
        return !previous || (now >= *previous && now - *previous >= std::chrono::milliseconds(delayMs));
    }

    class ContextClock
    {
        std::optional<Identity> m_Identity;
        std::optional<Clock::time_point> m_Observed;
    public:
        enum class Change { Same, New, Invalid, ClockRollback };
        void Reset() { m_Identity.reset(); m_Observed.reset(); }
        Change Observe(const Context& context, Clock::time_point now)
        {
            if (!context.Valid()) { Reset(); return Change::Invalid; }
            if (!m_Identity || *m_Identity != context.identity)
            {
                m_Identity = context.identity; m_Observed = now; return Change::New;
            }
            const bool rollback = m_Observed && now < *m_Observed;
            m_Observed = now;
            return rollback ? Change::ClockRollback : Change::Same;
        }
    };

    class HealPlanner
    {
        ContextClock m_Context;
        std::optional<Clock::time_point> m_Attempt, m_Completed;
        bool m_Healing = false;
    public:
        void Reset() { m_Context.Reset(); m_Attempt.reset(); m_Completed.reset(); m_Healing = false; }
        std::optional<int> Tick(const Context& context, HealSettings settings, Clock::time_point now)
        {
            const auto change = m_Context.Observe(context, now);
            if (change != ContextClock::Change::Same) { m_Attempt.reset(); m_Completed.reset(); m_Healing = false; }
            if (change == ContextClock::Change::Invalid || change == ContextClock::Change::ClockRollback) return std::nullopt;
            if (settings.mode != HealMode::Instant && settings.mode != HealMode::Progressive) { Reset(); return std::nullopt; }
            settings = Normalize(settings);
            const int usable = context.identity.maxHealth - HealthReserve;
            const int trigger = HealthReserve + PercentFloor(usable, settings.trigger);
            const int target = HealthReserve + PercentCeil(usable, settings.target);
            if (context.health >= target)
            {
                if (m_Healing) m_Completed = now;
                m_Healing = false;
                return std::nullopt;
            }
            if (!m_Healing)
            {
                if (context.health > trigger || !Due(m_Completed, now, settings.cooldownMs)) return std::nullopt;
                m_Healing = true;
            }
            if (!Due(m_Attempt, now, settings.intervalMs)) return std::nullopt;
            m_Attempt = now; // Failed native attempts are throttled as well.
            return settings.mode == HealMode::Instant ? target : std::min(target, context.health + settings.pointsPerTick);
        }
    };

    class ArmorPlanner
    {
        ContextClock m_Context;
        std::optional<Clock::time_point> m_Attempt;
    public:
        void Reset() { m_Context.Reset(); m_Attempt.reset(); }
        // Observe every active service tick, even while an optional heal-linked
        // refill is waiting for a heal. It shares the same cooldown as Auto Armor.
        std::optional<int> Tick(const Context& context, ArmorSettings settings, Clock::time_point now,
            bool attempt = true, bool healTriggered = false)
        {
            const auto change = m_Context.Observe(context, now);
            if (change != ContextClock::Change::Same) m_Attempt.reset();
            if (change == ContextClock::Change::Invalid || change == ContextClock::Change::ClockRollback || !attempt) return std::nullopt;
            if (context.identity.maxArmor < 1 || context.armor < 0 || context.armor > context.identity.maxArmor) return std::nullopt;
            settings = Normalize(settings);
            const int trigger = PercentFloor(context.identity.maxArmor, settings.trigger);
            const int target = PercentCeil(context.identity.maxArmor, settings.target);
            if (context.armor >= target || (!healTriggered && context.armor > trigger) || !Due(m_Attempt, now, settings.cooldownMs)) return std::nullopt;
            m_Attempt = now;
            return target;
        }
    };

    inline bool MayApplyHealth(const Identity& captured, const Context& current, int value)
    {
        return current.Valid() && current.identity == captured && value > current.health && value <= current.identity.maxHealth;
    }
    inline bool MayApplyArmor(const Identity& captured, const Context& current, int value)
    {
        return current.Valid() && current.identity == captured && current.armor >= 0
            && value > current.armor && value <= current.identity.maxArmor && value <= 100;
    }
}
