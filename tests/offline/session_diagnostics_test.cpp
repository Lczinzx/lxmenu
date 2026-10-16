#include "SessionDiagnosticsTest.hpp"
#include "game/features/network/SessionDiagnostics.cpp"
#include "types/network/netEvent.hpp"
#include <thread>

void Check(bool ok,const char* label)
{ if(!ok)throw std::runtime_error(label);std::cout<<"PASS "<<label<<'\n'; }
int main() { try {
    using namespace YimMenu;
    using namespace YimMenu::Features;
    using namespace DiagnosticTest;
    ConnectionDiagnostics counts;
    Check(counts.Read()==ConnectionObservations{},"transport counters begin empty");
    for(int type:{-1,0,1,4,5,8,999})counts.ObserveTransport(type);
    Check(counts.Read()==ConnectionObservations{},"unrelated transport events leave counters untouched");
    counts.ObserveTransport(static_cast<int>(rage::netEvent::Type::ConnectionError));
    counts.ObserveTransport(static_cast<int>(rage::netEvent::Type::ConnectionClosed));
    counts.ObserveTransport(static_cast<int>(rage::netEvent::Type::BandwidthExceeded));
    counts.ObserveTransport(static_cast<int>(rage::netEvent::Type::OutOfMemory));
    counts.ObserveKickMessage();
    Check(counts.Read()==ConnectionObservations{1,1,1,1,1},"actual transport enum values map to diagnostic counters");
    std::vector<std::thread> threads;
    for(int i=0;i<4;++i)threads.emplace_back([&]{for(int j=0;j<1000;++j)counts.ObserveTransport(3);});
    for(auto& thread:threads)thread.join();
    Check(counts.Read().closed==4001&&counts.Read().errors==1,"concurrent transport callbacks do not lose increments");
    auto sample=ReadSessionSnapshot();
    Check(sample.signedIn&&sample.signedOnline&&sample.cloudAvailable&&sample.credentialsValid,"account availability sampled independently from overlay");
    Check(!sample.overlay&&!sample.localNatAvailable&&sample.hostRelay==-1&&infoCalls==0,"inactive session does not dereference local gamer info or query relay");
    active=started=true;players=12;host=0;strict=true;relay=true;
    gamerInfo.m_NatType=99;gamerInfo.m_ForceRelays=true;
    sample=ReadSessionSnapshot();
    Check(sample.strictNatWarning&&sample.localNatAvailable&&sample.localNatRaw==99&&sample.forceRelays,"NAT values are observed raw without invented enum interpretation");
    Check(sample.hostRelay==1&&relayCalls==1,"connected remote host relay is observed");
    Check(gamerInfo.m_NatType==99&&gamerInfo.m_ForceRelays,"sampling does not overwrite NAT or force relay fields");
    relay=false;sample=ReadSessionSnapshot();
    Check(sample.hostRelay==0,"direct remote host connection is distinct from unavailable relay data");
    for(int invalid:{-1,32,255}) {host=invalid;const auto before=relayCalls;sample=ReadSessionSnapshot();Check(sample.hostRelay==-1&&relayCalls==before,"invalid host index never reaches relay native");}
    host=local;const auto selfCalls=relayCalls;sample=ReadSessionSnapshot();
    Check(sample.hostRelay==-1&&relayCalls==selfCalls,"local host is not misreported as a remote direct connection");
    host=0;hostConnected=false;const auto disconnectedCalls=relayCalls;sample=ReadSessionSnapshot();
    Check(sample.hostRelay==-1&&relayCalls==disconnectedCalls,"departed host is not queried for relay status");
    playerValid=false;const auto invalidInfoCalls=infoCalls;sample=ReadSessionSnapshot();
    Check(!sample.localNatAvailable&&infoCalls==invalidInfoCalls,"invalid local player is not dereferenced");
    playerValid=true;infoAvailable=false;sample=ReadSessionSnapshot();
    Check(!sample.localNatAvailable&&sample.localNatRaw==0&&!sample.forceRelays,"missing gamer info is explicitly unavailable rather than NAT zero");
    commandsAvailable=false;sample=ReadSessionSnapshot();
    Check(!sample.compatiblePool&&!sample.fastJoin&&!sample.poolReady&&!sample.fastJoinReady,"missing option commands are handled without changing settings");
    logs.clear();_SessionDiagnostics.Restart();_SessionDiagnostics.Tick();const auto logCount=logs.size();const auto readCount=reads;
    Check(logCount==2&&logs[1].find("schema=2")!=std::string::npos&&logs[1].find("detail_reason=not_exposed")!=std::string::npos,"actual diagnostic adapter emits explicit limits with connection and NAT fields");
    _SessionDiagnostics.Tick();
    Check(logs.size()==logCount&&reads==readCount,"rapid script ticks do not repeat native sampling or log writes");
    g_ConnectionDiagnostics.ObserveTransport(2);g_ConnectionDiagnostics.ObserveKickMessage();
    _SessionDiagnostics.Restart();_SessionDiagnostics.Tick();
    Check(logs.back().find("transport_error_2=1")!=std::string::npos&&logs.back().find("kick_messages=1")!=std::string::npos,"network callback counters reach actual script-thread log");
    Check(logs.back().find("reason=heartbeat")==std::string::npos,"observed transport errors are not labelled as verified heartbeat failure");
    return 0;
} catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;} }
