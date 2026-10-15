#include "game/backend/TeleportHistory.hpp"
#include <iostream>
#include <stdexcept>
#include <limits>
void check(bool ok, const char* name) { if (!ok) throw std::runtime_error(name); std::cout << "PASS " << name << '\n'; }
int main()
{
    using namespace YimMenu::TeleportHistory;
    History history;
    Context ctx{10,10,100,100,1};
    Point origin{0,0,0,90}, target{50,60,10,180};
    check(!history.UndoTarget(ctx) && !history.RepeatTarget(ctx), "empty teleport history cannot undo or repeat");
    check(!history.Record({{},origin,target}) && !history.Record({ctx,{NAN,0,0,0},target}), "invalid context and nonfinite origin rejected");
    check(!history.Record({ctx,origin,{0,0,std::numeric_limits<float>::infinity(),0}}), "nonfinite destination rejected");
    check(!history.Record({ctx,origin,{1000001,0,0,0}}), "out of range position rejected");
    check(!history.Record({ctx,origin,{1,1,1,0}}), "no displacement does not consume an undo slot");
    check(history.Record({ctx,origin,target}) && history.Size()==1, "successful displacement records an origin");
    check(history.UndoTarget(ctx)==origin && history.RepeatTarget(ctx)==target, "undo uses origin while repeat uses destination");
    check(!history.ConfirmUndo(ctx,target) && history.Size()==1, "failed native relocation does not consume undo history");
    check(history.ConfirmUndo(ctx,origin) && !history.UndoTarget(ctx), "successful undo consumes exactly one entry");
    check(history.RepeatTarget(ctx)==target, "undo preserves the last destination for repeat");
    history.Record({ctx,origin,target});
    auto changed=ctx; changed.entity=11;
    check(!history.UndoTarget(changed) && !history.RepeatTarget(ctx), "vehicle change clears incompatible history");
    history.Record({ctx,origin,target}); changed=ctx; changed.pedModel=101;
    check(!history.UndoTarget(changed), "character model change invalidates undo");
    history.Record({ctx,origin,target}); changed=ctx; ++changed.epoch;
    check(!history.UndoTarget(changed), "new session epoch invalidates undo with reused handles");
    history.Record({ctx,origin,target}); changed=ctx; changed.entity=22;
    history.Match(changed); history.Match(ctx);
    check(!history.UndoTarget(ctx) && !history.RepeatTarget(ctx), "observed intermediate vehicle change invalidates history after returning to original");
    for(int i=0;i<25;++i)history.Record({ctx,{float(i*10),0,0,0},{float(i*10+5),0,0,0}});
    check(history.Size()==20, "teleport history is bounded to twenty entries");
    for(int i=24;i>=5;--i){auto p=history.UndoTarget(ctx);check(p&&p->x==i*10&&history.ConfirmUndo(ctx,*p), "bounded history unwinds in newest-first order");}
    history.Clear();
    check(history.Size()==0&&!history.RepeatTarget(ctx), "manual clear drops undo and repeat state");
}
