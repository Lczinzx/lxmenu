#include "game/backend/LiveRankPlan.hpp"
#include <functional>
#include <iostream>
#include <stdexcept>
namespace P=YimMenu::RankPlan;
namespace L=YimMenu::LiveRankPlan;
void Check(bool ok,const char* text){if(!ok)throw std::runtime_error(text);std::cout<<"PASS "<<text<<'\n';}
struct Backend
{
    P::Clock::time_point now{std::chrono::seconds(10)};
    P::Context context{{2,0,42,123,111,7,8},P::Availability::Ready};
    std::optional<L::Values> values=L::Values{30,177100,30,177100};
    int writes=0, yields=0, reads=0;bool accept=true;YimMenu::joaat_t stat=0;int value=0;bool save=false;
    std::function<void()> onYield,onValues,onWrite;std::function<void(int)> onRead;
    auto Now(){return now;}
    auto Read(){++reads;if(onRead)onRead(reads);return context;}
    auto ValuesFor(const P::Identity&){if(onValues)onValues();return values;}
    bool Write(YimMenu::joaat_t s,int v,bool saved){++writes;stat=s;value=v;save=saved;if(onWrite)onWrite();return accept;}
    void Yield(){++yields;if(onYield)onYield();}
    P::Request Request(){return *P::Prepare(context,120,now);}
};
int main(){try{
    Backend b;auto q=b.Request();q.rank=0;
    Check(L::Execute(q,b)==L::Result::InvalidRequest&&!b.writes,"invalid rank performs no native write");
    b={};q=b.Request();b.now+=std::chrono::seconds(6);
    Check(L::Execute(q,b)==L::Result::Expired&&!b.writes,"expired click cannot start live rank attempt");
    b={};q=b.Request();b.context.availability=P::Availability::Transition;
    Check(L::Execute(q,b)==L::Result::Unavailable&&!b.writes,"transition is refused before native write");
    b={};q=b.Request();++b.context.identity.generation;
    Check(L::Execute(q,b)==L::Result::TargetChanged&&!b.writes,"reused player slot cannot receive captured request");
    b={};q=b.Request();b.values.reset();
    Check(L::Execute(q,b)==L::Result::Unavailable&&!b.writes,"unavailable stat or session baseline prevents write");
    b={};q=b.Request();b.values->sessionRank=0;
    Check(L::Execute(q,b)==L::Result::Unavailable&&!b.writes,"invalid active rank prevents write");
    b={};q=b.Request();b.onValues=[&]{++b.context.identity.character;};
    Check(L::Execute(q,b)==L::Result::TargetChanged&&!b.writes,"character changing during baseline read cancels write");
    b={};q=b.Request();b.onValues=[&]{b.now+=std::chrono::seconds(6);};
    Check(L::Execute(q,b)==L::Result::Expired&&!b.writes,"slow baseline read cannot bypass freshness limit");
    b={};q=b.Request();b.values=L::Values{q.rank,q.rp,q.rank,q.rp};
    Check(L::Execute(q,b)==L::Result::Observed&&!b.writes,"already matching live and stored values require no write");
    b={};q=b.Request();b.accept=false;
    Check(L::Execute(q,b)==L::Result::NativeRejected&&b.writes==1&&!b.yields,"native rejection performs no retry or observation wait");
    b={};q=b.Request();b.onYield=[&]{b.values=L::Values{q.rank,q.rp,q.rank,q.rp};};
    Check(L::Execute(q,b)==L::Result::Observed&&b.writes==1&&b.yields==1,"game update on next frame is observed without another write");
    Check(b.stat==L::XPStat(0)&&b.stat!=P::GiftStat(0)&&b.value==q.rp&&b.save,"live path writes only active character XP with save requested");
    b={};b.context.identity.character=1;q=b.Request();b.onWrite=[&]{b.values=L::Values{q.rank,q.rp,q.rank,q.rp};};
    Check(L::Execute(q,b)==L::Result::Observed&&b.stat==L::XPStat(1),"second character uses its own XP stat");
    b={};q=b.Request();b.onWrite=[&]{b.values=L::Values{q.rank,q.rp,30,177100};};
    Check(L::Execute(q,b)==L::Result::NotObserved&&b.writes==1&&b.yields==L::MaximumObservations-1,"stored stats alone never count as live session success and stalled clock is bounded");
    b={};q=b.Request();b.onWrite=[&]{b.values=L::Values{30,177100,q.rank,q.rp};};
    Check(L::Execute(q,b)==L::Result::NotObserved&&b.writes==1,"session fields alone never count as complete observation");
    b={};q=b.Request();b.onYield=[&]{b.now+=std::chrono::seconds(3);};
    Check(L::Execute(q,b)==L::Result::NotObserved&&b.yields==1&&b.writes==1,"elapsed observation deadline stops without retrying write");
    b={};q=b.Request();b.onYield=[&]{b.context.availability=P::Availability::Offline;};
    Check(L::Execute(q,b)==L::Result::InterruptedAfterWrite&&b.writes==1,"disconnect during observation stops further actions");
    b={};q=b.Request();b.onYield=[&]{++b.context.identity.rid;};
    Check(L::Execute(q,b)==L::Result::InterruptedAfterWrite&&b.writes==1,"account changing during observation cannot receive more writes");
    b={};q=b.Request();int samples=0;b.onValues=[&]{if(++samples==2){b.values=L::Values{q.rank,q.rp,q.rank,q.rp};++b.context.identity.epoch;}};
    Check(L::Execute(q,b)==L::Result::InterruptedAfterWrite,"matching values from a new session do not report success");
    b={};q=b.Request();b.onWrite=[&]{b.values.reset();};
    Check(L::Execute(q,b)==L::Result::NotObserved&&b.writes==1,"lost state readings never confirm native acceptance as rank change");
    Check(L::XPStat(-1)==0&&L::XPStat(2)==0,"invalid character has no live XP stat");
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
