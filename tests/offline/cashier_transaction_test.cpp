#include "ShoppingTest.hpp"
#include "game/features/recovery/FreeShopping.cpp"
using namespace YimMenu;
using namespace YimMenu::Features;
using namespace YimMenu::ShoppingTest;
void Check(bool ok,const char* label){if(!ok)throw std::runtime_error(label);std::cout<<"PASS "<<label<<'\n';}
void Start(joaat_t action,joaat_t category){rage::scrNativeCallContext ctx;ctx.args[1]=category;ctx.args[2]=action;NetGameServerBasketStartHook(&ctx);}
bool Add(BASKET_ITEM_DATA* item,int qty=10){rage::scrNativeCallContext ctx;ctx.args[0]=reinterpret_cast<std::uintptr_t>(item);ctx.args[1]=qty;NetGameServerBasketAddItemHook(&ctx);return ctx.result!=0;}
int main(){std::cout.setf(std::ios::unitbuf);try{
    const std::array<std::pair<joaat_t,joaat_t>,4> chips{{
        {"NET_SHOP_ACTION_BUY_CASINO_CHIPS"_J,"CATEGORY_CASINO_CHIPS"_J},
        {"NET_SHOP_ACTION_SELL_CASINO_CHIPS"_J,"CATEGORY_CASINO_CHIP_REASON"_J},
        {"NET_SHOP_ACTION_SELL_CASINO_CHIPS"_J,"OTHER"_J},
        {"OTHER"_J,"CATEGORY_CASINO_CHIPS"_J}}};
    for(auto [action,category]:chips){
        Reset();_FreeShopping.SetState(true);Start(action,category);
        BASKET_ITEM_DATA item{123,456,1000,7};const auto copy=item;const bool accepted=Add(&item);
        Check(accepted && calls.size()==1 && calls[0].quantity==10 && std::memcmp(&item,&copy,sizeof(item))==0 && calls[0].data[2]==1000,"cashier basket retains price quantity and item without coupon");
    }
    Reset();_FreeShopping.SetState(true);Start(chips[1].first,chips[1].second);accepts=false;BASKET_ITEM_DATA item{123,456,1000,7};
    Check(!Add(&item)&&calls.size()==1,"cashier rejection is returned unchanged without retry");
    Reset();_FreeShopping.SetState(false);Start("OTHER"_J,"OTHER"_J);item={123,456,1000,7};
    Check(Add(&item)&&calls.size()==1&&item.Price==1000,"disabled free shopping preserves normal basket");
    Reset();_FreeShopping.SetState(true);Start("OTHER"_J,"OTHER"_J);item={123,456,1000,7};
    Check(Add(&item)&&calls.size()==2&&item.Price==0&&calls[1].data[0]==FreePurchaseCoupon,"existing non-casino purchase behavior is preserved");
    Reset();_FreeShopping.SetState(true);Start("OTHER"_J,"OTHER"_J);
    Check(!Add(nullptr)&&nullCalls==1,"null basket item is delegated without DLL dereference");
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
