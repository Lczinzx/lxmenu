#include <iostream>
#include <stdexcept>
#include "../../src/game/backend/SessionTrace.hpp"
void check(bool v,const char* msg){if(!v)throw std::runtime_error(msg);std::cout<<"PASS "<<msg<<'\n';}
int main(){
using namespace YimMenu;SessionTrace trace;SessionSnapshot s;
auto e=trace.Observe(s,1000);check(e&&e->sinceTraceMs==0&&e->observedSessionMs==0,"first sample starts observation clock");
check(!trace.Observe(s,2000),"unchanged sample avoids log spam");
s.overlay=true;e=trace.Observe(s,3000);check(e&&e->changed,"Home overlay change recorded");
s.active=true;s.started=true;s.players=5;s.hostIndex=2;e=trace.Observe(s,5000);check(e&&e->observedSessionMs==0,"observed session age starts on active session");
s.hostIndex=4;e=trace.Observe(s,9000);check(e&&e->observedSessionMs==4000&&e->snapshot.hostIndex==4,"host change preserves observed session age");
s.players=1;e=trace.Observe(s,305000);check(e&&e->observedSessionMs==300000&&e->snapshot.players==1,"player loss after five minutes recorded without assigning a cause");
check(!trace.Observe(s,306000),"stable isolated sample is not repeatedly logged");
e=trace.Observe(s,365000);check(e&&!e->changed,"periodic stable summary emitted after sixty seconds");
s.transition=true;e=trace.Observe(s,366000);check(e&&e->snapshot.transition,"transition recorded separately from player loss");
s.active=false;s.started=false;e=trace.Observe(s,367000);check(e&&e->observedSessionMs==0,"session end clears observed age");
s.active=true;s.started=true;e=trace.Observe(s,400000);check(e&&e->observedSessionMs==0,"new session restarts observed age");
s.fastJoinReady=true;e=trace.Observe(s,400100);check(e&&e->snapshot.fastJoinReady,"callback readiness changes recorded");
SessionTrace actual;s={};s.active=s.started=true;s.players=12;s.hostIndex=0;
actual.Observe(s,114531);s.players=1;s.hosting=true;s.hostIndex=5;e=actual.Observe(s,299671);
check(e&&e->peerLoss&&!e->sessionEnded&&e->previousPlayers==12&&e->observedSessionMs==185140,"user log reproduces peer loss at three minutes five seconds without assigning a cause");
s.active=s.started=false;e=actual.Observe(s,309717);
check(e&&e->sessionEnded&&!e->peerLoss&&e->observedSessionMs==0&&e->previousObservedSessionMs==195186,"session end retains previous observed duration separately from inactive age");
SessionTrace nat;s={};s.active=s.started=true;s.players=4;nat.Observe(s,0);s.strictNatWarning=true;e=nat.Observe(s,1000);
check(e&&e->changed&&e->snapshot.strictNatWarning&&!e->peerLoss,"NAT warning changes produce diagnostics without implying disconnection");
s.connection.closed=1;e=nat.Observe(s,2000);check(e&&e->changed&&e->snapshot.connection.closed==1,"transport counters trigger a log even when session membership stays stable");
s.transition=true;s.players=1;e=nat.Observe(s,3000);check(e&&!e->peerLoss,"intentional transition is not labelled as unexplained peer loss");
SessionTrace solo;s={};s.active=s.started=true;s.players=1;solo.Observe(s,0);s.hosting=true;e=solo.Observe(s,1000);check(e&&!e->peerLoss,"existing solo session is not labelled as a new peer loss");
}
