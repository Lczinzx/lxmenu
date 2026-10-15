#include <iostream>
#include <atomic>
#include <limits>
#include <stdexcept>
#include "LocalTeleportTestState.hpp"
#include "../../src/game/backend/Self.hpp"

namespace YimMenu
{
    std::atomic<bool> g_Running{true};
    // Keep the real Self.hpp; its cached object resolves to the simulated self
    // handle, independently from the PLAYER_PED_ID native's live identity.
    Self::Self() : m_SelfPed(LocalTeleportTest::SelfSentinel), m_SelfPlayer(0), m_Vehicle(0) {}
}
#include "../../src/game/backend/LocalTeleport.cpp"

void Check(bool ok, const char* name)
{
    if (!ok) throw std::runtime_error(name);
    std::cout << "PASS " << name << '\n';
}

namespace Test = YimMenu::LocalTeleportTest;
namespace Local = YimMenu::LocalTeleport;
using YimMenu::Ped;
using YimMenu::Self;

void Tick() { Local::lifecycle.Tick(); }
void Reset()
{
    YimMenu::g_Running = true;
    Test::Reset();
    Local::Clear();
    Tick();
}
bool Record(rage::fvector3 destination = {50, 60, 10})
{
    auto ped = Self::GetPed();
    const auto captured = Local::Capture(ped, destination);
    if (!captured) return false;
    const int entity = captured->context.entity;
    Test::entities[entity].position = destination;
    Local::Commit(captured);
    return Local::history.Size() == 1;
}

int main()
{
    Check(Test::nativeReads == 0 && Test::positionWrites == 0, "registering the real history service does not access game natives");
    Reset();
    Check(!Local::Undo() && !Local::Repeat() && Test::positionWrites == 0, "empty real backend cannot move the character");
    Check(Record() && Local::history.Size() == 1, "real capture and commit record a confirmed local teleport");
    Check(Local::Undo() && Test::entities[1].position == rage::fvector3{0, 0, 0}
        && Local::history.Size() == 0 && Test::collisionRequests == 1 && Test::headingWrites == 1,
        "real undo requests collision restores origin and consumes one entry");
    Check(Local::Repeat() && Test::teleports == 1 && Test::entities[1].position == rage::fvector3{50, 60, 10},
        "real repeat invokes the original ped movement boundary with the last confirmed destination");

    Reset(); Record(); Test::applyMoves = false;
    Check(!Local::Undo() && Local::history.Size() == 1, "failed movement does not consume the undo slot");
    Test::applyMoves = true;
    Check(Local::Undo() && Local::history.Size() == 0, "undo remains retryable after a movement failure");
    Test::applyMoves = false;
    Check(!Local::Repeat() && Test::teleports == 1, "repeat reports failure when the simulated game refuses movement");

    Reset();
    auto ped = Self::GetPed();
    const auto pending = Local::Capture(ped, {50, 60, 10});
    Local::Commit(pending);
    Check(pending && Local::history.Size() == 0, "commit ignores an unconfirmed destination");
    Test::entities[1].position = {51, 60, 10};
    Local::Commit(pending);
    Check(Local::history.Size() == 1 && Local::history.RepeatTarget(pending->context)->x == 51,
        "commit stores the observed destination within native movement tolerance");

    Reset();
    Ped remote(2);
    const int readsBefore = Test::nativeReads;
    Check(!Local::Capture(remote, {50, 60, 10}) && Local::history.Size() == 0 && Test::nativeReads == readsBefore,
        "remote ped capture returns before session or entity reads and never records");
    auto remoteEntry = YimMenu::TeleportHistory::Entry{{2, 2, 102, 102, Local::epoch}, {0, 0, 0, 0}, {50, 60, 10, 0}};
    Test::entities[2].position = {50, 60, 10};
    Local::Commit(remoteEntry);
    Check(Local::history.Size() == 0 && Test::positionWrites == 0, "remote-context commit cannot create local history or move an entity");

    Reset(); ped = Self::GetPed();
    Check(!Local::Capture(ped, {std::numeric_limits<float>::quiet_NaN(), 0, 0})
        && !Local::Capture(ped, {1000001, 0, 0}), "real capture rejects nonfinite and out of range destinations");
    Test::throwPositionRead = true;
    Check(!Local::Capture(ped, {50, 60, 10}), "capture contains entity read exceptions without changing the original teleport outcome");
    Test::throwPositionRead = false;
    const auto readFailure = Local::Capture(ped, {50, 60, 10});
    Test::throwPositionRead = true;
    Local::Commit(readFailure);
    Test::throwPositionRead = false;
    Check(Local::history.Size() == 0, "commit contains read exceptions without recording unconfirmed movement");

    Reset(); Record(); Test::entities[1].controlled = false;
    const int writesBefore = Test::positionWrites;
    Check(!Local::Undo() && !Local::Repeat() && Test::positionWrites == writesBefore,
        "loss of local entity control prevents undo and repeat dispatch");
    Test::entities[1].controlled = true;
    Check(Local::Undo(), "temporary control loss does not consume history");

    Reset(); Test::entities[1].vehicle = 10;
    Check(Record() && Local::history.Size() == 1 && Test::entities[1].position == rage::fvector3{0, 0, 0},
        "vehicle capture binds the controlled vehicle and preserves ped coordinates");
    Check(Local::Undo() && Test::entities[10].position == rage::fvector3{0, 0, 0}, "real undo moves the bound vehicle");

    Reset(); Test::entities[1].vehicle = 10; Record();
    Test::entities[1].vehicle = 11; Tick();
    Test::entities[1].vehicle = 10; Tick();
    Check(!Local::Undo() && !Local::Repeat() && Test::positionWrites == 0,
        "real service invalidates vehicle A to B to A without an intervening history action");

    Reset(); Test::entities[1].vehicle = 10; Record(); Local::Undo();
    Test::entities[1].vehicle = 11; Tick(); Test::entities[1].vehicle = 10; Tick();
    Check(Local::history.Size() == 0 && !Local::Repeat(),
        "context changes also invalidate repeat after all undo entries were consumed");

    Reset(); Test::entities[1].vehicle = 10; Record();
    Test::entities[1].vehicle = 0; Tick();
    Test::entities[1].vehicle = 10; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "leaving and reentering the same vehicle cannot revive history");

    Reset(); Record(); Test::entities[1].model = 201; Tick();
    Test::entities[1].model = 101; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "real service invalidates ped model A to B to A between actions");

    Reset(); Test::entities[1].vehicle = 10; Record();
    Test::entities[10].model = 210; Tick(); Test::entities[10].model = 110; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "real service invalidates vehicle model A to B to A between actions");

    Reset(); Record(); Test::selfPed = Test::realPed = 2; Tick();
    Test::selfPed = Test::realPed = 1; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "real service invalidates local ped A to B to A between actions");

    Reset(); Record(); Test::entities[1].dead = true; Tick();
    Test::entities[1].dead = false; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "death and revival cannot revive previous history");

    Reset(); Record(); Test::entities[1].exists = false; Tick();
    Test::entities[1].exists = true; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "temporary loss of local ped invalidates previous history");

    Reset(); Record(); Test::transitioning = true; Tick();
    Check(!Local::Undo() && !Local::Repeat() && Test::positionWrites == 0,
        "active network transition prevents history movement");
    Test::transitioning = false; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "history stays empty after transition ends");

    Reset(); Record(); Test::switching = true; Tick(); Test::switching = false; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "player switch clears history before the old identity returns");

    Reset(); Record(); Test::sessionActive = Test::sessionStarted = true; Tick();
    Test::sessionActive = Test::sessionStarted = false; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "offline to online to offline changes invalidate history with reused handles");

    Reset(); Record(); Test::realPed = 2; // Self remains the previous ped for this tick.
    ped = Self::GetPed();
    Check(!Local::Capture(ped, {80, 0, 0}), "capture rejects the stale Self ped when PLAYER_PED_ID already changed");
    Check(!Local::Undo() && !Local::Repeat() && Test::positionWrites == 0,
        "undo and repeat never move a stale Self ped that differs from the live local player");
    Test::realPed = 1; Tick();
    Check(!Local::Undo() && !Local::Repeat(), "live identity mismatch invalidates history even after cached identity catches up");

    Reset(); ped = Self::GetPed();
    const auto beforeSwitch = Local::Capture(ped, {50, 60, 10});
    Test::entities[1].vehicle = 10; Tick();
    Test::entities[10].position = {50, 60, 10};
    Local::Commit(beforeSwitch);
    Check(Local::history.Size() == 0, "commit cannot attach a pending ped teleport to a newly entered vehicle");

    Reset(); Record(); Local::Clear();
    Check(!Local::Undo() && !Local::Repeat(), "manual clear removes both the undo stack and last destination");

    Reset(); Record(); YimMenu::g_Running = false;
    const int stoppedReads = Test::nativeReads, stoppedLocalReads = Test::localPedReads;
    Tick(); ped = Self::GetPed();
    Local::Commit(beforeSwitch);
    Check(!Local::Capture(ped, {50, 60, 10}) && !Local::Undo() && !Local::Repeat()
        && Test::nativeReads == stoppedReads && Test::localPedReads == stoppedLocalReads && Test::positionWrites == 0,
        "stopped runtime never reads game natives or dispatches history movement");
}
