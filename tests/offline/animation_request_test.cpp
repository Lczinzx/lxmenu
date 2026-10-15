#include "../../src/game/backend/AnimationRequest.hpp"
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

void check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}

int main()
{
    using namespace YimMenu::AnimationRequest;
    check(ValidIdentifier("anim@mp_player_intupperthumbs_up") && ValidIdentifier("idle_a"), "normal dictionary and animation names accepted");
    check(!ValidIdentifier("") && !ValidIdentifier("idle\na") && !ValidIdentifier(" idle_a") && !ValidIdentifier(std::string(128, 'a')), "empty control whitespace and oversized identifiers rejected");
    check(!ValidDuration(-1) && ValidDuration(0) && ValidDuration(600) && !ValidDuration(601), "duration range bounded before native conversion");
    check(DurationMilliseconds(0) == -1 && DurationMilliseconds(600) == 600000, "indefinite and bounded milliseconds converted correctly");
    check(Flags(true, true, true) == 49 && Flags(false, false, true) == 0 && Flags(true, true, false) == 17, "movement flag only applies to upper body animations");
    check(PedIdentity{7, 99}.Matches(7, 99) && !PedIdentity{7, 99}.Matches(8, 99) && !PedIdentity{7, 99}.Matches(7, 100) && !PedIdentity{}.Matches(0, 0), "character handle and model both required");

    using Clock = std::chrono::steady_clock;
    auto now = Clock::time_point{};
    int requests = 0, yields = 0;
    bool current = true, loaded = false;
    auto run = [&](auto yield) {
        return WaitForDictionary([&] { return loaded; }, [&] { return current; }, [&] { ++requests; }, yield, [&] { return now; });
    };
    auto result = run([&] { ++yields; now += std::chrono::seconds(1); });
    check(result == LoadResult::TimedOut && requests == 1 && yields == 5, "unavailable dictionary stops after five seconds without repeated requests");

    now = {}; requests = yields = 0;
    result = run([&] { ++yields; now += std::chrono::milliseconds(50); loaded = true; });
    check(result == LoadResult::Ready && requests == 1 && yields == 1, "ready dictionary resumes after yield");

    loaded = false; current = true; requests = yields = 0;
    result = run([&] { ++yields; current = false; });
    check(result == LoadResult::Cancelled && requests == 1 && yields == 1, "character change or stop cancels pending load");

    loaded = true; current = false; requests = yields = 0;
    result = run([&] { ++yields; });
    check(result == LoadResult::Cancelled && requests == 0 && yields == 0, "cancelled request cannot apply even if dictionary is ready");

    current = true;
    result = run([&] { ++yields; });
    check(result == LoadResult::Ready && requests == 0 && yields == 0, "already loaded dictionary does not request or yield again");

    int releases = 0;
    requests = 0;
    {
        DictionaryLease borrowed;
        result = WaitForDictionary([] { return true; }, [] { return true; }, [&] {
            borrowed.RequestDictionary([&] { ++requests; }, [&] { ++releases; });
        }, [] {}, [&] { return now; });
        check(result == LoadResult::Ready && !borrowed.OwnsRequest(), "already loaded dictionary is borrowed without acquiring ownership");
    }
    check(requests == 0 && releases == 0, "borrowed dictionaries are never removed by editor cleanup");

    now = {}; requests = releases = 0;
    {
        DictionaryLease timedOut;
        result = WaitForDictionary([] { return false; }, [] { return true; }, [&] {
            timedOut.RequestDictionary([&] { ++requests; }, [&] { ++releases; });
        }, [&] { now += std::chrono::seconds(1); }, [&] { return now; });
        check(result == LoadResult::TimedOut && timedOut.OwnsRequest(), "timed out load retains ownership until its scope exits");
    }
    check(requests == 1 && releases == 1, "timeout releases its own streaming request exactly once");

    now = {}; current = true; requests = releases = 0;
    {
        DictionaryLease cancelled;
        result = WaitForDictionary([] { return false; }, [&] { return current; }, [&] {
            cancelled.RequestDictionary([&] { ++requests; }, [&] { ++releases; });
        }, [&] { current = false; }, [&] { return now; });
        check(result == LoadResult::Cancelled, "lease-backed request observes cancellation");
    }
    check(requests == 1 && releases == 1, "cancelled load releases owned request once");

    requests = releases = 0;
    const auto invalidClip = [&] {
        DictionaryLease lease;
        lease.RequestDictionary([&] { ++requests; }, [&] { ++releases; });
        return false;
    };
    check(!invalidClip() && requests == 1 && releases == 1, "invalid clip or early return releases requested dictionary");

    requests = releases = 0;
    try
    {
        DictionaryLease failed;
        failed.RequestDictionary([&] { ++requests; throw std::runtime_error("request failure"); }, [&] { ++releases; });
    }
    catch (const std::runtime_error&) {}
    check(requests == 1 && releases == 1, "request failure unwinds owned dictionary lease");

    releases = 0;
    std::optional<DictionaryLease> playback;
    {
        DictionaryLease load;
        load.RequestDictionary([] {}, [&] { ++releases; });
        playback.emplace(std::move(load));
        check(!load.OwnsRequest() && playback->OwnsRequest() && releases == 0, "successful load transfers ownership to playback");
    }
    check(releases == 0, "transferred request stays alive after load scope ends");
    playback.reset();
    check(releases == 1, "playback destruction releases request even without an available character");

    releases = 0;
    {
        DictionaryLease oldPlayback, replacement;
        oldPlayback.RequestDictionary([] {}, [&] { ++releases; });
        replacement = std::move(oldPlayback);
        oldPlayback.Reset();
        check(releases == 0 && replacement.OwnsRequest(), "same-dictionary replacement retains previous editor request");
        replacement.Reset(); replacement.Reset();
        check(releases == 1, "replaced playback releases a transferred request only once");
    }

    releases = 0;
    DictionaryLease* pending = nullptr;
    {
        DictionaryLease suspended;
        PendingLeaseRegistration registration(pending, suspended);
        suspended.RequestDictionary([] {}, [&] { ++releases; });
        check(pending == &suspended && pending->OwnsRequest(), "pending fiber registers its owned lease for lifecycle cleanup");
        pending->Reset();
        check(releases == 1 && !suspended.OwnsRequest(), "lifecycle cleanup releases a suspended pending request immediately");
    }
    check(pending == nullptr && releases == 1, "pending registration clears without double releasing its request");
}
