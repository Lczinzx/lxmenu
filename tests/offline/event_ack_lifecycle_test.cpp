#include "EventAckTest.hpp"
#include <cstring>
#include <stdexcept>
#ifndef EVENT_ACK_SOURCE
#define EVENT_ACK_SOURCE "../../src/game/hooks/Network/HandleNetGameEvent.cpp"
#endif
#include EVENT_ACK_SOURCE

namespace
{
    using namespace YimMenu;
    using namespace YimMenu::Hooks;
    alignas(std::uint32_t) std::array<std::uint8_t, 0x30000> memory{};
    rage::netEventMgr* manager = reinterpret_cast<rage::netEventMgr*>(memory.data());
    CNetGamePlayer source{0, 11};
    unsigned ackCalls = 0, sendCalls = 0;
    bool firstAck = true;
    std::function<void(unsigned)> onAck;
    std::function<void()> onSend;
    void Check(bool condition, const char* text)
    {
        if (!condition) throw std::runtime_error(text);
        std::cout << "PASS " << text << '\n';
    }
    void Reset(std::uint8_t index = 0)
    {
        memory.fill(0xCC); manager = reinterpret_cast<rage::netEventMgr*>(memory.data());
        source = {index, 11}; EventAckTest::target = {1, 22};
        EventAckTest::targetHandle = &EventAckTest::target;
        ackCalls = sendCalls = 0; firstAck = true; onAck = {}; onSend = {};
        EventAckTest::filter = [] { return false; };
        Pointers.NetEventMgr = &manager;
        Pointers.EventAck = [](std::uintptr_t address, CNetGamePlayer* target, std::uint32_t index, std::uint32_t bits) {
            if (address != reinterpret_cast<std::uintptr_t>(manager) + 0x2C408 + 0x778 * source.m_PlayerIndex
                || target != &EventAckTest::target || index != 7 || bits != 0xA5)
                throw std::runtime_error("ACK argument changed");
            ++ackCalls;
            if (onAck) onAck(ackCalls);
            return firstAck;
        };
        Pointers.SendEventAck = [](rage::netEventMgr* mgr, CNetGamePlayer* sender) {
            if (mgr != manager || sender != &source) throw std::runtime_error("flush argument changed");
            ++sendCalls; if (onSend) onSend();
        };
    }
    bool Unchanged() { return std::ranges::all_of(memory, [](auto byte) { return byte == 0xCC; }); }
    void Dispatch()
    {
        rage::datBitBuffer buffer;
        Network::ReceiveNetGameEvent(Player{&source}, static_cast<std::uint16_t>(rage::netGameEvent::Type::SCRIPTED_GAME_EVENT), 7, 0xA5, buffer);
    }
    void Direct(CNetGamePlayer* sender, CNetGamePlayer* target)
    {
        SendEventAck(manager, sender, target, 7, 0xA5);
    }
}

int main()
{
    try
    {
        for (auto index : {0, 31})
        {
            Reset(static_cast<std::uint8_t>(index)); Dispatch();
            const auto offset = 0x118 * 7 + 4 * index + 0x458;
            std::uint32_t stored{}; std::memcpy(&stored, memory.data() + offset, sizeof(stored));
            Check(ackCalls == 1 && sendCalls == 0 && stored == 0xA5,
                index == 0 ? "valid source slot zero preserves ACK and cache" : "valid source slot 31 preserves ACK and cache");
        }
        Reset(); firstAck = false; Dispatch();
        Check(ackCalls == 2 && sendCalls == 1, "unacknowledged valid event preserves original retry and flush counts");
        Reset(); source.m_MessageId = 0; EventAckTest::target.m_MessageId = 0; Dispatch();
        Check(ackCalls == 1 && !Unchanged(), "zero message identities remain valid and are not assigned a guessed range");
        for (auto index : {32, 255})
        {
            Reset(static_cast<std::uint8_t>(index)); Direct(&source, &EventAckTest::target);
            Check(!ackCalls && !sendCalls && Unchanged(), index == 32 ? "source slot 32 cannot mutate ACK cache" : "departed source slot 255 cannot mutate ACK cache");
        }
        for (auto index : {32, 255})
        {
            Reset(); EventAckTest::target.m_PlayerIndex = static_cast<std::uint8_t>(index); Direct(&source, &EventAckTest::target);
            Check(!ackCalls && !sendCalls && Unchanged(), index == 32 ? "target slot 32 cannot mutate ACK cache" : "departed target slot 255 cannot mutate ACK cache");
        }
        Reset(); Direct(nullptr, &EventAckTest::target);
        Check(!ackCalls && Unchanged(), "null source cannot enter ACK functions or cache");
        Reset(); Direct(&source, nullptr);
        Check(!ackCalls && Unchanged(), "null target cannot enter ACK functions or cache");
        Reset(); manager = nullptr; Direct(&source, &EventAckTest::target);
        Check(!ackCalls && Unchanged(), "null manager cannot enter ACK functions or cache");
        Reset(); EventAckTest::filter = [] { source.m_PlayerIndex = 255; return false; }; Dispatch();
        Check(!ackCalls && !sendCalls && Unchanged(), "source leaving during filter cannot write a stale ACK");
        Reset(); EventAckTest::filter = [] { source.m_PlayerIndex = 2; return false; }; Dispatch();
        Check(!ackCalls && !sendCalls && Unchanged(), "source migrating to another slot during filter cannot acknowledge another slot");
        Reset(); EventAckTest::filter = [] { source.m_MessageId = 33; return false; }; Dispatch();
        Check(!ackCalls && !sendCalls && Unchanged(), "source slot reuse with a different message identity cannot receive old ACK");
        Reset(); EventAckTest::filter = [] { EventAckTest::target.m_PlayerIndex = 2; return false; }; Dispatch();
        Check(!ackCalls && !sendCalls && Unchanged(), "target migration during filter cannot receive a stale ACK");
        Reset(); EventAckTest::filter = [] { EventAckTest::target.m_MessageId = 33; return false; }; Dispatch();
        Check(!ackCalls && !sendCalls && Unchanged(), "target reuse during filter cannot receive a stale ACK");
        Reset(); onAck = [](unsigned) { source.m_PlayerIndex = 255; }; Direct(&source, &EventAckTest::target);
        Check(ackCalls == 1 && !sendCalls && Unchanged(), "source leaving inside first ACK stops cache write");
        Reset(); firstAck = false; onAck = [](unsigned) { source.m_MessageId = 33; }; Direct(&source, &EventAckTest::target);
        Check(ackCalls == 1 && !sendCalls && Unchanged(), "source reuse inside first ACK stops flush and retry");
        Reset(); firstAck = false; onSend = [] { EventAckTest::target.m_PlayerIndex = 255; }; Direct(&source, &EventAckTest::target);
        Check(ackCalls == 1 && sendCalls == 1 && Unchanged(), "target leaving during flush stops retry and cache write");
        Reset(); firstAck = false; onAck = [](unsigned call) { if (call == 2) source.m_PlayerIndex = 255; }; Direct(&source, &EventAckTest::target);
        Check(ackCalls == 2 && sendCalls == 1 && Unchanged(), "source leaving during second ACK stops final cache write");
        Reset(); EventAckTest::filter = [] { return true; }; Dispatch();
        Check(!ackCalls && !sendCalls && Unchanged(), "allowed legitimate event keeps original no-ACK-hook behavior");
        Reset(); Pointers.NetEventMgr = nullptr; Dispatch();
        Check(!ackCalls && Unchanged(), "missing manager storage is ignored after event filtering");
        Reset(); manager = nullptr; Dispatch();
        Check(!ackCalls && Unchanged(), "missing active manager is ignored after event filtering");
        for (auto index : {0, 31})
        {
            Reset(); EventAckTest::target.m_PlayerIndex = static_cast<std::uint8_t>(index); Dispatch();
            Check(ackCalls == 1 && !Unchanged(), index == 0 ? "target slot zero preserves valid ACK behavior" : "target slot 31 preserves valid ACK behavior");
        }
        Reset();
        rage::datBitBuffer buffer;
        Network::ReceiveNetGameEvent(Player{nullptr}, static_cast<std::uint16_t>(rage::netGameEvent::Type::SCRIPTED_GAME_EVENT), 7, 0xA5, buffer);
        Check(!ackCalls && Unchanged(), "dispatcher ignores a null source before inspecting its event");
        Reset(); EventAckTest::targetHandle = nullptr; Dispatch();
        Check(!ackCalls && Unchanged(), "dispatcher ignores a missing local target before inspecting its event");
        Reset(); EventAckTest::filter = [] { EventAckTest::targetHandle = nullptr; return false; }; Dispatch();
        Check(ackCalls == 1 && !Unchanged(), "captured stable target keeps original behavior when only the self lookup changes");
        Reset(); onAck = [](unsigned) { EventAckTest::target.m_MessageId = 33; }; Direct(&source, &EventAckTest::target);
        Check(ackCalls == 1 && !sendCalls && Unchanged(), "target reuse inside first ACK stops final cache write");
    }
    catch (const std::exception& error) { std::cerr << "FAIL " << error.what() << '\n'; return 1; }
}
