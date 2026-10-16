#pragma once
#include "core/util/Joaat.hpp"
#include <array>
#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>

namespace YimMenu::RankPlan
{
    using Clock = std::chrono::steady_clock;
    inline constexpr int MinimumRank = 1, MaximumRank = 8000;
    inline constexpr auto MaximumSnapshotAge = std::chrono::seconds(5);
    // Factual GTA RP thresholds for ranks 1..100; no rank-bar implementation is
    // incorporated. Reference numeric table:
    // https://github.com/VenomXNL/XNLRankBar/blob/master/XNLRankBar/client.lua#L140-L145
    inline constexpr auto RankThresholds = std::to_array<int>({
        0, 800, 2100, 3800, 6100, 9500, 12500, 16000, 19800, 24000, 28500,
        33400, 38700, 44200, 50200, 56400, 63000, 69900, 77100, 84700, 92500,
        100700, 109200, 118000, 127100, 136500, 146200, 156200, 166500, 177100,
        188000, 199200, 210700, 222400, 234500, 246800, 259400, 272300, 285500,
        299000, 312700, 326800, 341000, 355600, 370500, 385600, 401000, 416600,
        432600, 448800, 465200, 482000, 499000, 516300, 533800, 551600, 569600,
        588000, 606500, 625400, 644500, 663800, 683400, 703300, 723400, 743800,
        764500, 785400, 806500, 827900, 849600, 871500, 893600, 916000, 938700,
        961600, 984700, 1008100, 1031800, 1055700, 1079800, 1104200, 1128800,
        1153700, 1178800, 1204200, 1229800, 1255600, 1281700, 1308100, 1334600,
        1361400, 1388500, 1415800, 1443300, 1471100, 1499100, 1527300, 1555800,
        1584350
    });
    static_assert(RankThresholds.size() == 100);
    inline constexpr bool ValidRank(int rank) { return rank >= MinimumRank && rank <= MaximumRank; }
    inline constexpr std::optional<int> RPForRank(int rank)
    {
        if (!ValidRank(rank)) return {};
        const std::int64_t r = rank;
        const std::int64_t rp = rank <= static_cast<int>(RankThresholds.size()) ? RankThresholds[rank - 1]
            : 25 * r * r + 23575 * r - 1023150;
        if (rp < 0 || rp > std::numeric_limits<int>::max()) return {};
        return static_cast<int>(rp);
    }
    static_assert(RPForRank(1) == 0 && RPForRank(98) == 1527300 && RPForRank(100) == 1584350);
    static_assert(RPForRank(120) == 2165850 && RPForRank(8000) == 1787576850);
    // This stat records a deferred request; it is not the active XP/rank state.
    inline constexpr joaat_t GiftStat(int character)
    {
        return character == 0 ? "MP0_CHAR_SET_RP_GIFT_ADMIN"_J
            : character == 1 ? "MP1_CHAR_SET_RP_GIFT_ADMIN"_J : 0;
    }
    struct Identity
    {
        int player = -1, character = -1, ped = 0;
        joaat_t model = 0;
        std::uint64_t rid = 0, epoch = 0, generation = 0;
        bool operator==(const Identity&) const = default;
        bool Valid() const
        {
            return player >= 0 && player < 32 && (character == 0 || character == 1)
                && ped != 0 && model != 0 && rid != 0 && epoch != 0 && generation != 0;
        }
    };
    enum class Availability { Unavailable, Offline, Transition, CharacterReadFailed, InvalidCharacter, NoPed, NoIdentity, NoFreemode, Ready };
    struct Context
    {
        Identity identity;
        Availability availability = Availability::Unavailable;
        bool Valid() const { return availability == Availability::Ready && identity.Valid(); }
    };
    struct Request
    {
        Identity target;
        int rank = 0, rp = 0;
        Clock::time_point capturedAt{};
        bool Valid() const { return target.Valid() && RPForRank(rank) == rp; }
    };
    inline std::optional<Request> Prepare(const Context& captured, int rank, Clock::time_point capturedAt)
    {
        const auto rp = RPForRank(rank);
        if (!captured.Valid() || !rp) return {};
        return Request{captured.identity, rank, *rp, capturedAt};
    }
    inline bool Fresh(Clock::time_point capturedAt, Clock::time_point now)
    {
        return now >= capturedAt && now - capturedAt <= MaximumSnapshotAge;
    }
    enum class Result { Accepted, InvalidRequest, Expired, ContextUnavailable, TargetChanged, NativeRejected };
    // One execution makes at most one stat write. There is no retry loop, rank
    // global spoof, RP multiplier update or session transition in this path.
    template<typename Backend> Result Execute(const Request& request, Backend& backend)
    {
        if (!request.Valid()) return Result::InvalidRequest;
        if (!Fresh(request.capturedAt, backend.Now())) return Result::Expired;
        const auto current = backend.Read();
        if (!current.Valid()) return Result::ContextUnavailable;
        if (current.identity != request.target) return Result::TargetChanged;
        // Re-read immediately before dispatch. Character selection and player
        // generation are part of the immutable clicked target, not GUI state.
        const auto confirmed = backend.Read();
        if (!confirmed.Valid()) return Result::ContextUnavailable;
        if (confirmed.identity != request.target) return Result::TargetChanged;
        if (!Fresh(request.capturedAt, backend.Now())) return Result::Expired;
        return backend.Write(GiftStat(request.target.character), request.rp, true) ? Result::Accepted : Result::NativeRejected;
    }
}
