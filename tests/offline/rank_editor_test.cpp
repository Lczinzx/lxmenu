#include "RankEditorTest.hpp"
#include <iostream>
#include <stdexcept>
#define LOGF(level, ...) YimMenu::RankEditorTest::Log(__VA_ARGS__)
#include "../../src/game/frontend/submenus/Recovery/RankEditor.cpp"

void Check(bool ok, const char* text)
{
    if (!ok) { std::cerr << "FAIL " << text << std::endl; throw std::runtime_error(text); }
    std::cout << "PASS " << text << std::endl;
}
int main()
{
    using namespace YimMenu;
    using namespace YimMenu::RankEditorTest;
    using namespace YimMenu::Submenus;
    namespace Plan = RankPlan;
    Reset();
    Check(ReadRankContext().Valid(), "actual rank adapter recognizes a ready local online character");
    g_Running = false;
    Check(!ReadRankContext().Valid(), "actual rank adapter stops during menu shutdown");
    Reset(); active = false;
    Check(ReadRankContext().availability == Plan::Availability::Offline && writes.empty(), "offline character cannot be targeted");
    Reset(); started = false;
    Check(ReadRankContext().availability == Plan::Availability::Offline, "session activation without session start is unavailable");
    Reset(); transition = true;
    Check(ReadRankContext().availability == Plan::Availability::Transition, "session transition is refused before reading character stats");
    Reset(); switching = true;
    Check(ReadRankContext().availability == Plan::Availability::Transition, "player switch is refused");
    Reset(); freemode = 0;
    Check(ReadRankContext().availability == Plan::Availability::NoFreemode, "rank request requires a loaded freemode script");
    Reset(); ped = 0;
    Check(ReadRankContext().availability == Plan::Availability::NoPed, "missing local ped is refused");
    Reset(); dead = true;
    Check(ReadRankContext().availability == Plan::Availability::NoPed, "dead character is refused");
    Reset(); modelIsPed = false;
    Check(ReadRankContext().availability == Plan::Availability::NoPed, "invalid ped model is refused");
    Reset(); characterReadable = false;
    Check(ReadRankContext().availability == Plan::Availability::CharacterReadFailed, "failed active-character native read never defaults to character zero");
    Reset(); character = 2;
    Check(ReadRankContext().availability == Plan::Availability::InvalidCharacter, "out-of-range active character is refused");
    Reset(); snapshot.reset();
    Check(ReadRankContext().availability == Plan::Availability::NoIdentity, "unavailable player snapshot is handled without dereferencing it");
    Reset(); resolves = false;
    Check(ReadRankContext().availability == Plan::Availability::NoIdentity, "stale player registry identity cannot be targeted");
    Reset(); auto changed = PlayerInfoSnapshot{}; changed.local = false;
    snapshot = std::make_shared<const PlayerInfoList>(PlayerInfoList{changed});
    Check(ReadRankContext().availability == Plan::Availability::NoIdentity, "remote player snapshot is never a rank target");
    Reset(); changed = {}; changed.identity.slot = 3;
    snapshot = std::make_shared<const PlayerInfoList>(PlayerInfoList{changed});
    Check(ReadRankContext().availability == Plan::Availability::NoIdentity, "local snapshot must match the live player slot");
    Reset(); auto view = CaptureRankView();
    Check(view.context.Valid() && view.rank == 30 && view.rp == 177100, "actual view reads current rank and XP from the selected character");
    rankReadable = rpReadable = false; view = CaptureRankView();
    Check(view.context.Valid() && !view.rank && !view.rp, "failed rank and XP reads remain explicitly unavailable");
    Reset(); auto request = Plan::Prepare(ReadRankContext(), 120, Plan::Clock::now());
    RankNativeBackend backend;
    Check(request && Plan::Execute(*request, backend) == Plan::Result::Accepted && writes.size() == 1
        && writes[0].stat == "MP0_CHAR_SET_RP_GIFT_ADMIN"_J && writes[0].value == 2165850 && writes[0].save,
        "actual adapter writes exactly the target RP once to character zero with persistence requested");
    Reset(); character = 1; request = Plan::Prepare(ReadRankContext(), 500, Plan::Clock::now());
    Check(Plan::Execute(*request, backend) == Plan::Result::Accepted && writes.size() == 1
        && writes[0].stat == "MP1_CHAR_SET_RP_GIFT_ADMIN"_J && writes[0].value == 17014350,
        "actual adapter targets character one when it is active");
    Reset(); request = Plan::Prepare(ReadRankContext(), 120, Plan::Clock::now()); accepts = false;
    const auto rejected = Plan::Execute(*request, backend);
    Check(rejected == Plan::Result::NativeRejected && writes.size() == 1
        && ResultMessage(rejected, *request).find("recusou") != std::string::npos,
        "actual native refusal produces a refusal result without automatic retries");
    Reset(); request = Plan::Prepare(ReadRankContext(), 120, Plan::Clock::now()); character = 1;
    Check(Plan::Execute(*request, backend) == Plan::Result::TargetChanged && writes.empty(), "actual adapter cancels a request after the active character changes");
    Reset(); request = Plan::Prepare(ReadRankContext(), 120, Plan::Clock::now());
    changed = {}; ++changed.identity.generation; snapshot = std::make_shared<const PlayerInfoList>(PlayerInfoList{changed});
    Check(Plan::Execute(*request, backend) == Plan::Result::TargetChanged && writes.empty(), "actual adapter cancels an old player-generation request");
    Reset(); request = Plan::Prepare(ReadRankContext(), 120, Plan::Clock::now());
    onCharacterRead = [] { onCharacterRead = [] { character = 1; }; };
    Check(Plan::Execute(*request, backend) == Plan::Result::TargetChanged && writes.empty(), "character changing at the final native read is cancelled before a write");
    Reset(); RankEditorState state; state.Queue(); state.Queue();
    Check(state.busy && jobs.size() == 1 && writes.empty(), "read refresh is asynchronous and coalesces while busy");
    Drain();
    Check(!state.busy && state.view.rank == 30 && state.view.rp == 177100 && writes.empty(), "refresh completion only reads rank and XP");
    request = Plan::Prepare(state.view.context, 120, state.view.capturedAt);
    state.Queue(*request); request->rank = 500; request->rp = *Plan::RPForRank(500); state.Queue(*request); Drain();
    Check(writes.size() == 1 && writes[0].value == 2165850 && !state.busy, "queued request owns the clicked rank and ignores duplicate dispatch while busy");
    Check(state.view.rank == 30 && state.message.find("aceito pela nativa") != std::string::npos
        && state.message.find("dependem do GTA") != std::string::npos,
        "native acceptance is reported separately from unchanged observed game rank");
    state.Queue(); Drain(); state.Queue(); Drain();
    Check(writes.size() == 1, "later automatic refreshes never repeat a previous rank write");
    Reset(); RankEditorState failed; rejectQueue = true; failed.Queue();
    Check(!failed.busy && jobs.empty() && !failed.message.empty(), "queue refusal clears busy and exposes the error");
    Reset(); const auto category = BuildRankEditorMenu();
    Check(category && category->name == "Nível do personagem" && category->items.size() == 1,
        "actual rank category registers a real drawable item");
    category->items.front()->Draw();
    Check(jobs.size() == 1 && writes.empty() && characterReads == 0, "drawing the rank panel queues reads without invoking GTA on the render thread");
    Drain(); rankInput = 120; click = "Aplicar nível ao personagem ativo"; category->items.front()->Draw();
    Check(jobs.size() == 1 && writes.empty(), "actual apply button queues exactly one request");
    rankInput = 500; category->items.front()->Draw(); Drain();
    Check(writes.size() == 1 && writes[0].value == 2165850, "changing a field while the apply job is busy cannot alter its captured rank");
    click = ""; category->items.front()->Draw(); Drain();
    Check(writes.size() == 1 && disabled.empty(), "subsequent panel rendering does not resend RP and leaves disabled stacks balanced");
    Reset(); request = Plan::Prepare(ReadRankContext(), 120, Plan::Clock::now());
    LiveRankNativeBackend liveBackend;
    applyLiveOnYield = true;
    Check(LiveRankPlan::Execute(*request, liveBackend) == LiveRankPlan::Result::Observed,
        "actual live adapter reads stored and active rank after simulated game update");
    Check(writes.size() == 1 && writes[0].stat == LiveRankPlan::XPStat(0) && yields == 1,
        "actual live adapter writes XP once instead of deferred gift stat");
    Reset(); request = Plan::Prepare(ReadRankContext(), 120, Plan::Clock::now()); accepts = false;
    Check(LiveRankPlan::Execute(*request, liveBackend) == LiveRankPlan::Result::NativeRejected && writes.size() == 1,
        "actual live adapter reports rejected XP native without fallback gift");
    Reset(); request = Plan::Prepare(ReadRankContext(), 120, Plan::Clock::now()); sessionRank = 0;
    Check(LiveRankPlan::Execute(*request, liveBackend) == LiveRankPlan::Result::Unavailable && writes.empty(),
        "actual live adapter refuses unavailable session rank before write");
    Reset(); rankInput = 120; click = "Tentar aplicar nesta sessão (experimental)"; applyLiveOnYield = true;
    category->items.front()->Draw();
    Check(jobs.size() == 1 && writes.empty(), "new live button queues captured request on game fiber");
    Drain();
    Check(writes.size() == 1 && writes[0].stat == LiveRankPlan::XPStat(0) && yields == 1 && disabled.empty(),
        "new live button reaches XP adapter and preserves balanced UI scopes");
    Check(LiveResultMessage(LiveRankPlan::Result::NotObserved).find("não foi confirmada") != std::string::npos,
        "accepted native with stale session never produces a success message");
    Check(logs.size()==1&&logs.front().find("result=observed")!=std::string::npos&&logs.front().find("native_accepted=true")!=std::string::npos,
        "actual live request logs one final observed outcome after verification");
    Reset(); request=Plan::Prepare(ReadRankContext(),120,Plan::Clock::now()); RankEditorState noEffect; noEffect.Queue(*request,true); Drain();
    Check(logs.size()==1&&logs.front().find("result=not_observed")!=std::string::npos&&logs.front().find("native_accepted=true")!=std::string::npos&&writes.size()==1,
        "accepted XP with unchanged session logs failure to observe without another write");
    Check(logs.front().find("first_session_rank=30")!=std::string::npos&&logs.front().find("last_session_rank=30")!=std::string::npos&&logs.front().find("123456789123")==std::string::npos,
        "rank diagnostic records actual before and last values without account identity");
    Reset(); request=Plan::Prepare(ReadRankContext(),120,Plan::Clock::now());accepts=false;RankEditorState rejectedLive;rejectedLive.Queue(*request,true);Drain();
    Check(logs.size()==1&&logs.front().find("result=native_rejected")!=std::string::npos&&logs.front().find("native_accepted=false")!=std::string::npos,
        "rejected XP native is distinguished from accepted but ineffective request");
    Reset(); request=Plan::Prepare(ReadRankContext(),120,Plan::Clock::now());sessionRank=0;RankEditorState unavailable;unavailable.Queue(*request,true);Drain();
    Check(logs.size()==1&&logs.front().find("result=unavailable")!=std::string::npos&&logs.front().find("write_attempted=false")!=std::string::npos&&writes.empty(),
        "missing active state reports no write rather than claiming instant rank");

}
