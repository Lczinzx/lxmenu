#pragma once
#include "RankPlan.hpp"

namespace YimMenu::LiveRankPlan
{
    // Native-only attempt: no gift stat, session transition or rank-global write.
    // A successful native return is never reported as an observed rank change.
    inline constexpr auto ObservationWindow = std::chrono::seconds(2);
    inline constexpr int MaximumObservations = 120;
    struct Values
    {
        int statsRank, statsRP, sessionRank, sessionRP;
        bool Valid() const
        {
            return RankPlan::ValidRank(statsRank) && RankPlan::ValidRank(sessionRank)
                && statsRP >= 0 && sessionRP >= 0;
        }
        bool Matches(const RankPlan::Request& request) const
        {
            return Valid() && statsRank == request.rank && sessionRank == request.rank
                && statsRP == request.rp && sessionRP == request.rp;
        }
    };
    inline constexpr joaat_t XPStat(int character)
    {
        return character == 0 ? "MP0_CHAR_XP_FM"_J
            : character == 1 ? "MP1_CHAR_XP_FM"_J : 0;
    }
    enum class Result { InvalidRequest, Expired, Unavailable, TargetChanged, NativeRejected,
        Observed, NotObserved, InterruptedAfterWrite };
    inline constexpr const char* ResultName(Result result)
    {
        switch (result)
        {
        case Result::InvalidRequest: return "invalid_request";
        case Result::Expired: return "expired";
        case Result::Unavailable: return "unavailable";
        case Result::TargetChanged: return "target_changed";
        case Result::NativeRejected: return "native_rejected";
        case Result::Observed: return "observed";
        case Result::NotObserved: return "not_observed";
        case Result::InterruptedAfterWrite: return "interrupted_after_write";
        }
        return "unknown";
    }

    template<class Backend> Result Execute(const RankPlan::Request& request, Backend& backend)
    {
        if (!request.Valid()) return Result::InvalidRequest;
        if (!RankPlan::Fresh(request.capturedAt, backend.Now())) return Result::Expired;
        const auto before = backend.Read();
        if (!before.Valid()) return Result::Unavailable;
        if (before.identity != request.target) return Result::TargetChanged;
        const auto baseline = backend.ValuesFor(request.target);
        const auto confirmed = backend.Read();
        if (!confirmed.Valid()) return Result::Unavailable;
        if (confirmed.identity != request.target) return Result::TargetChanged;
        if (!RankPlan::Fresh(request.capturedAt, backend.Now())) return Result::Expired;
        if (!baseline || !baseline->Valid()) return Result::Unavailable;
        if (baseline->Matches(request)) return Result::Observed;
        if (!backend.Write(XPStat(request.target.character), request.rp, true)) return Result::NativeRejected;

        const auto deadline = backend.Now() + ObservationWindow;
        for (int observation = 0; observation < MaximumObservations; ++observation)
        {
            const auto current = backend.Read();
            if (!current.Valid() || current.identity != request.target) return Result::InterruptedAfterWrite;
            const auto values = backend.ValuesFor(request.target);
            const auto after = backend.Read();
            if (!after.Valid() || after.identity != request.target) return Result::InterruptedAfterWrite;
            if (values && values->Matches(request)) return Result::Observed;
            if (backend.Now() >= deadline || observation + 1 == MaximumObservations) break;
            backend.Yield();
        }
        // The request may have been accepted even when session state stayed old.
        // Do not repeat writes, roll back a concurrent game update or force a join.
        return Result::NotObserved;
    }
}
