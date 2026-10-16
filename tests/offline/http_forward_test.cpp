#include "common.hpp"
#include "game/hooks/Anticheat/HttpStartRequest.cpp"
void Check(bool ok,const char* label) {if(!ok) throw std::runtime_error(label);std::cout<<"PASS "<<label<<'\n';}
int main() { std::cout.setf(std::ios::unitbuf);try {
    // A previously matched request must reach the game unchanged, including
    // host/path pointers and all other bytes (the game owns this object).
    alignas(void*) std::array<unsigned char,0x1910> request{};
    auto host="prod.ros.rockstargames.com";
    auto path="/cloud/11/cloudservices/commerce.asmx/GameTransactions.asmx/Bonus";
    std::memcpy(request.data()+0x18F8,&host,sizeof(host));
    std::memcpy(request.data()+0x1900,&path,sizeof(path));
    const auto original=request;
    YimMenu::Hooks::Anticheat::HttpStartRequest(request.data());
    Check(request==original,"transaction HTTP request bytes are preserved");
    Check(HttpTest::calls==1 && HttpTest::forwarded==request.data(),"transaction request reaches original exactly once");
    HttpTest::calls=0;path="/catalogue";std::memcpy(request.data()+0x1900,&path,sizeof(path));const auto catalogue=request;
    YimMenu::Hooks::Anticheat::HttpStartRequest(request.data());
    Check(request==catalogue && HttpTest::calls==1,"catalogue HTTP requests retain original behavior");
    HttpTest::calls=0;YimMenu::Hooks::Anticheat::HttpStartRequest(nullptr);
    Check(HttpTest::forwarded==nullptr && HttpTest::calls==1,"hook does not dereference request storage before original handler");
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;} }
