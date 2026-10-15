#include "game/backend/RankPlan.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>

namespace Plan = YimMenu::RankPlan;
void Check(bool ok, const char* text)
{
    if (!ok) { std::cerr << "FAIL " << text << std::endl; throw std::runtime_error(text); }
    std::cout << "PASS " << text << std::endl;
}
struct Backend
{
    Plan::Clock::time_point now{std::chrono::seconds(10)};
    Plan::Context context{{2, 0, 42, 123, 111111111111ULL, 7, 8}, Plan::Availability::Ready};
    std::optional<Plan::Context> second;
    int reads = 0, writes = 0;
    bool accepted = true, saved = false;
    YimMenu::joaat_t stat = 0;
    int rp = -1;
    auto Now() const { return now; }
    auto Read() { ++reads; return reads == 2 && second ? *second : context; }
    bool Write(YimMenu::joaat_t key, int value, bool save)
    { ++writes; stat = key; rp = value; saved = save; return accepted; }
};
int main()
{
    Check(!Plan::RPForRank(0) && !Plan::RPForRank(-1) && !Plan::RPForRank(8001)
        && !Plan::RPForRank(std::numeric_limits<int>::min()) && !Plan::RPForRank(std::numeric_limits<int>::max()),
        "rank domain rejects values outside 1..8000 without overflow");
    Check(Plan::RPForRank(1) == 0 && Plan::RPForRank(2) == 800 && Plan::RPForRank(20) == 84700
        && Plan::RPForRank(50) == 448800, "low-rank RP uses exact non-quadratic threshold anchors");
    Check(Plan::RPForRank(97) == 1499100 && Plan::RPForRank(98) == 1527300
        && Plan::RPForRank(99) == 1555800 && Plan::RPForRank(100) == 1584350
        && Plan::RPForRank(101) == 1612950, "rank table and high-rank formula meet at the expected boundary");
    Check(Plan::RPForRank(120) == 2165850 && Plan::RPForRank(500) == 17014350
        && Plan::RPForRank(8000) == 1787576850, "requested and maximum rank RP fit the signed native integer");
    bool monotonic = true;
    for (int rank = 2; rank <= Plan::MaximumRank; ++rank)
        monotonic &= *Plan::RPForRank(rank) > *Plan::RPForRank(rank - 1);
    Check(monotonic, "all 8000 rank thresholds are strictly increasing");
    Check(Plan::GiftStat(0) == "MP0_CHAR_SET_RP_GIFT_ADMIN"_J && Plan::GiftStat(1) == "MP1_CHAR_SET_RP_GIFT_ADMIN"_J
        && Plan::GiftStat(-1) == 0 && Plan::GiftStat(2) == 0, "gift stat selects only the two validated character slots");
    Backend b;
    auto request = Plan::Prepare(b.context, 120, b.now);
    Check(request && request->target == b.context.identity && request->rank == 120 && request->rp == 2165850,
        "prepare owns the clicked identity and requested rank");
    auto invalid = b.context; invalid.identity.character = 2;
    Check(!Plan::Prepare(invalid, 120, b.now) && !Plan::Prepare(b.context, 0, b.now),
        "prepare refuses invalid character and invalid rank");
    Check(Plan::Fresh(b.now, b.now) && Plan::Fresh(b.now, b.now + Plan::MaximumSnapshotAge)
        && !Plan::Fresh(b.now, b.now + Plan::MaximumSnapshotAge + std::chrono::nanoseconds(1))
        && !Plan::Fresh(b.now, b.now - std::chrono::nanoseconds(1)), "snapshot age bounds include the limit and reject future or expired samples");
    Check(Plan::Execute(*request, b) == Plan::Result::Accepted && b.reads == 2 && b.writes == 1
        && b.stat == Plan::GiftStat(0) && b.rp == 2165850 && b.saved,
        "accepted execution revalidates twice and dispatches exactly one saved native write");
    b = {}; b.accepted = false;
    Check(Plan::Execute(*request, b) == Plan::Result::NativeRejected && b.writes == 1,
        "native refusal is returned without retrying the request");
    b = {}; auto corrupt = *request; ++corrupt.rp;
    Check(Plan::Execute(corrupt, b) == Plan::Result::InvalidRequest && b.reads == 0 && b.writes == 0,
        "forged RP differing from the exact target rank is rejected before natives");
    b = {}; b.now += Plan::MaximumSnapshotAge + std::chrono::seconds(1);
    Check(Plan::Execute(*request, b) == Plan::Result::Expired && b.reads == 0 && b.writes == 0,
        "expired queued requests never read or write game state");
    b = {}; b.context.availability = Plan::Availability::Transition;
    Check(Plan::Execute(*request, b) == Plan::Result::ContextUnavailable && b.writes == 0,
        "transition prevents the write");
    const auto original = request->target;
    std::vector<Plan::Identity> changed(7, original);
    ++changed[0].player; changed[1].character = 1; ++changed[2].ped; ++changed[3].model;
    ++changed[4].rid; ++changed[5].epoch; ++changed[6].generation;
    bool allDiscarded = true;
    for (const auto& identity : changed)
    {
        b = {}; b.context.identity = identity;
        allDiscarded &= Plan::Execute(*request, b) == Plan::Result::TargetChanged && b.writes == 0;
    }
    Check(allDiscarded, "slot character ped model account session and player-generation changes all discard the queued target");
    b = {}; b.second = b.context; b.second->identity.character = 1;
    Check(Plan::Execute(*request, b) == Plan::Result::TargetChanged && b.reads == 2 && b.writes == 0,
        "a character change during the final context recheck cancels dispatch");
    b = {}; b.second = b.context; b.second->availability = Plan::Availability::Offline;
    Check(Plan::Execute(*request, b) == Plan::Result::ContextUnavailable && b.writes == 0,
        "a session lost between context rechecks cancels dispatch");
    b = {}; b.context.identity.character = 1;
    request = Plan::Prepare(b.context, 1, b.now);
    Check(request && Plan::Execute(*request, b) == Plan::Result::Accepted && b.stat == Plan::GiftStat(1) && b.rp == 0,
        "rank one converts to zero RP and dispatches once only when the mock native accepts it");
}
