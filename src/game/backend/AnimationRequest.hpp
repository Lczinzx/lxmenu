#pragma once
#include <chrono>
#include <cstdint>
#include <functional>
#include <string_view>
#include <utility>

namespace YimMenu::AnimationRequest
{
    inline bool ValidIdentifier(std::string_view name)
    {
        if (name.empty() || name.size() > 127) return false;
        for (const unsigned char ch : name)
            if (ch <= 32 || ch >= 127) return false;
        return true;
    }

    inline bool ValidDuration(int seconds) { return seconds >= 0 && seconds <= 600; }
    inline int DurationMilliseconds(int seconds) { return seconds == 0 ? -1 : seconds * 1000; }
    inline int Flags(bool loop, bool upperBody, bool allowMovement)
    {
        return (loop ? 1 : 0) | (upperBody ? 16 : 0) | (upperBody && allowMovement ? 32 : 0);
    }

    struct PedIdentity
    {
        int handle = 0;
        std::uint32_t model = 0;
        bool Matches(int currentHandle, std::uint32_t currentModel) const
        {
            return handle != 0 && model != 0 && handle == currentHandle && model == currentModel;
        }
    };

    enum class LoadResult { Ready, TimedOut, Cancelled };

    // Empty means borrowed: this editor must never release someone else's
    // already-loaded dictionary. Moving transfers this editor's request once.
    class DictionaryLease
    {
        std::function<void()> m_Release;
    public:
        DictionaryLease() = default;
        ~DictionaryLease() { Reset(); }
        DictionaryLease(const DictionaryLease&) = delete;
        DictionaryLease& operator=(const DictionaryLease&) = delete;
        DictionaryLease(DictionaryLease&& other) noexcept : m_Release(std::exchange(other.m_Release, {})) {}
        DictionaryLease& operator=(DictionaryLease&& other) noexcept
        {
            if (this != &other)
            {
                Reset();
                m_Release = std::exchange(other.m_Release, {});
            }
            return *this;
        }
        bool OwnsRequest() const { return static_cast<bool>(m_Release); }
        void Reset()
        {
            auto release = std::exchange(m_Release, {});
            if (release) release();
        }
        template<typename Request, typename Release>
        void RequestDictionary(Request request, Release release)
        {
            Reset();
            // Register cleanup before invoking a request which may fail.
            m_Release = std::move(release);
            request();
        }
    };

    // A pending fiber can be suspended during shutdown. Expose its owned request
    // for immediate cleanup without relying on DeleteFiber to unwind C++ locals.
    class PendingLeaseRegistration
    {
        DictionaryLease*& m_Slot;
        DictionaryLease* m_Lease;
    public:
        PendingLeaseRegistration(DictionaryLease*& slot, DictionaryLease& lease) : m_Slot(slot), m_Lease(&lease) { m_Slot = &lease; }
        ~PendingLeaseRegistration() { if (m_Slot == m_Lease) m_Slot = nullptr; }
        PendingLeaseRegistration(const PendingLeaseRegistration&) = delete;
        PendingLeaseRegistration& operator=(const PendingLeaseRegistration&) = delete;
    };

    // Callbacks allow the same timeout/cancellation logic to be checked without GTA.
    template<typename Loaded, typename Current, typename Request, typename Yield, typename Now>
    LoadResult WaitForDictionary(Loaded loaded, Current current, Request request, Yield yield, Now now)
    {
        if (!current()) return LoadResult::Cancelled;
        if (loaded()) return LoadResult::Ready;
        const auto started = now();
        request();
        while (true)
        {
            if (!current()) return LoadResult::Cancelled;
            if (now() - started >= std::chrono::seconds(5)) return LoadResult::TimedOut;
            if (loaded()) return LoadResult::Ready;
            yield();
        }
    }
}
