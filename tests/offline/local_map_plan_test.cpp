#include "../../src/game/backend/LocalMapPlan.hpp"
#include <iostream>
#include <limits>
#include <map>
#include <set>

namespace Map = YimMenu::LocalMapPlan;
void Check(bool ok, const char* label)
{
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}
template<typename Action> bool Rejects(Action action)
{
    try { action(); } catch (const std::exception&) { return true; }
    return false;
}
std::string ObjectXml()
{
    return "<Placement><ModelHash>0x12345678</ModelHash><Type>3</Type><PositionRotation>"
        "<X>1.25</X><Y>-2</Y><Z>3e1</Z><Pitch>720</Pitch><Roll>-450</Roll><Yaw>725</Yaw>"
        "</PositionRotation></Placement>";
}
std::string Document(const std::string& body) { return "<SpoonerPlacements>" + body + "</SpoonerPlacements>"; }
std::string Replace(std::string text, std::string_view before, std::string_view after)
{
    const auto found = text.find(before);
    if (found == text.npos) throw std::runtime_error("invalid test fixture replacement");
    text.replace(found, before.size(), after);
    return text;
}
Map::Placement Object(std::uint32_t model = 1)
{
    Map::Placement item;
    item.model = model;
    item.x = 10; item.y = -20; item.z = 30;
    return item;
}
struct Backend
{
    using Clock = std::chrono::steady_clock;
    Clock::time_point now{};
    bool current = true, rejectConfigure = false, throwConfigure = false, capacitiesReady = true;
    int validChecks = 0, invalidAtCheck = 0, cancelAtValidation = 0, creates = 0, failCreateAt = 0, yields = 0;
    int delayedUntilYield = 0, cancelAtYield = 0, cancelAtConfigure = 0, configures = 0, removed = 0;
    std::set<std::uint32_t> loaded;
    std::vector<std::uint32_t> requests, releases;
    std::map<int, std::uint32_t> alive;
    std::set<int> refuseRemoval;
    std::vector<Map::Owned>* observedOwned = nullptr;
    std::vector<Map::Owned>* observedPending = nullptr;
    std::size_t requiredOwnedCapacity = 0, requiredPendingCapacity = 0;

    bool ValidModel(std::uint32_t model)
    {
        ++validChecks;
        if (validChecks == cancelAtValidation) current = false;
        return model != 0 && validChecks != invalidAtCheck;
    }
    bool Current() const { return current; }
    Clock::time_point Now() const { return now; }
    bool Loaded(std::uint32_t model) const { return loaded.contains(model); }
    void Request(std::uint32_t model)
    {
        requests.push_back(model);
        if (delayedUntilYield == 0) loaded.insert(model);
    }
    void Release(std::uint32_t model) { releases.push_back(model); }
    void Yield()
    {
        ++yields; now += std::chrono::seconds(1);
        if (delayedUntilYield > 0 && yields >= delayedUntilYield && !requests.empty()) loaded.insert(requests.back());
        if (yields == cancelAtYield) current = false;
    }
    int Create(const Map::Placement& item)
    {
        ++creates;
        if (observedOwned) capacitiesReady &= observedOwned->capacity() >= requiredOwnedCapacity;
        if (observedPending) capacitiesReady &= observedPending->capacity() >= requiredPendingCapacity;
        if (creates == failCreateAt) return 0;
        const int handle = 1000 + creates;
        alive[handle] = item.model;
        return handle;
    }
    bool Configure(const Map::Owned&, const Map::Placement&)
    {
        ++configures;
        if (configures == cancelAtConfigure) current = false;
        if (throwConfigure) throw std::runtime_error("configured native failure");
        return !rejectConfigure;
    }
    bool Remove(const Map::Owned& object)
    {
        const auto found = alive.find(object.handle);
        if (found == alive.end() || found->second != object.model) return true;
        if (refuseRemoval.contains(object.handle)) return false;
        alive.erase(found); ++removed;
        return true;
    }
};
struct Fixture
{
    Backend backend;
    std::vector<Map::Owned> owned, pending;
    std::uint32_t requested = 0;
    void Import(const Map::Plan& plan)
    {
        backend.observedOwned = &owned; backend.observedPending = &pending;
        backend.requiredOwnedCapacity = owned.size() + plan.objects.size();
        backend.requiredPendingCapacity = plan.objects.size();
        Map::Import(plan, owned, pending, requested, backend);
    }
};
int main()
{
    const auto xml = Document(ObjectXml());
    const auto plan = Map::Parse(xml);
    const auto& first = plan.objects.at(0);
    Check(plan.objects.size() == 1 && first.model == 0x12345678 && first.x == 1.25f && first.y == -2.f && first.z == 30.f
        && first.pitch == 0 && first.roll == -90 && first.yaw == 5, "real XML parser reads numeric hashes coordinates exponent values and normalized rotations");
    Check(!first.dynamic && first.frozen && first.visible && first.gravity && first.collision && first.opacity == 255,
        "missing optional Menyoo fields use the explicit local object defaults");
    const auto flags = Map::Parse(Replace(xml, "</Placement>", "<Dynamic>true</Dynamic><FrozenPos>0</FrozenPos><IsVisible>false</IsVisible>"
        "<HasGravity>1</HasGravity><IsCollisionProof>true</IsCollisionProof><OpacityLevel>128</OpacityLevel>"
        "<Attachment isAttached=\"false\"/><ObjectProperties><TextureVariation>0</TextureVariation></ObjectProperties></Placement>"));
    const auto& flagged = flags.objects[0];
    Check(flagged.dynamic && !flagged.frozen && !flagged.visible && flagged.gravity && !flagged.collision && flagged.opacity == 128,
        "Menyoo flags are read precisely including inverted IsCollisionProof semantics");
    Check(Map::Parse("<?xml version=\"1.0\" encoding=\"UTF-8\"?><!--local-->" + xml).objects.size() == 1
        && Map::Parse(Replace(xml, "<X>1.25</X>", "<X><![CDATA[1.25]]></X>")).objects[0].x == 1.25f,
        "ordinary XML declaration comments and a single CDATA scalar remain supported");
    Check(Map::Parse(Replace(xml, "0x12345678", "4294967295")).objects[0].model == 0xFFFFFFFFU
        && Map::Parse(Replace(xml, "0x12345678", "0XFFFFFFFF")).objects[0].model == 0xFFFFFFFFU,
        "full unsigned decimal and hexadecimal model hashes are preserved without narrowing");
    Check(Rejects([&] { Map::Parse(Replace(xml, "<Type>3</Type>", "<Type>1</Type>")); })
        && Rejects([&] { Map::Parse(Replace(xml, "<Type>3</Type>", "<Type>2</Type>")); }),
        "ped and vehicle placements reject the whole file before an import plan exists");
    bool invalidHashes = true;
    for (const auto hash : {"0", "-1", "4294967296", "0x100000000", "0x", "123junk"})
        invalidHashes &= Rejects([&] { Map::Parse(Replace(xml, "0x12345678", hash)); });
    Check(invalidHashes, "zero negative overflowing incomplete and trailing-junk model hashes are rejected");
    Check(Rejects([&] { Map::Parse(Replace(xml, "<Type>3</Type>", "")); })
        && Rejects([&] { Map::Parse(Replace(xml, "<X>1.25</X>", "")); }),
        "required type and position scalars cannot be omitted");
    bool invalidNumbers = true;
    for (const auto value : {"nan", "NaN", "inf", "-inf", "1e400", "1.25junk", "", "   "})
        invalidNumbers &= Rejects([&] { Map::Parse(Replace(xml, "<X>1.25</X>", std::string("<X>") + value + "</X>")); });
    Check(invalidNumbers, "nonfinite overflowing partial and blank coordinates are rejected");
    Check(Rejects([&] { Map::Parse(Replace(xml, "<X>1.25</X>", "<X>1000001</X>")); })
        && Rejects([&] { Map::Parse(Replace(xml, "<Yaw>725</Yaw>", "<Yaw>360001</Yaw>")); }),
        "raw position and rotation limits are checked before angle normalization");
    Check(Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<OpacityLevel>-1</OpacityLevel></Placement>")); })
        && Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<OpacityLevel>256</OpacityLevel></Placement>")); }),
        "opacity outside the native byte range is rejected");
    Check(Rejects([&] { Map::Parse(Replace(xml, "<X>1.25</X>", "<X>1.25</X><X>9</X>")); })
        && Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<Dynamic>0</Dynamic><Dynamic>1</Dynamic></Placement>")); }),
        "duplicate numeric and boolean scalar fields cannot choose an ambiguous first value");
    Check(Rejects([&] { Map::Parse(Replace(xml, "<X>1.25</X>", "<X>1<extra/>2</X>")); })
        && Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<Dynamic>true<extra/></Dynamic></Placement>")); }),
        "mixed text and nested elements in a scalar are rejected even when text comes first");
    Check(Rejects([&] { Map::Parse(Replace(xml, "<X>1.25</X>", "<X><![CDATA[1]]>2</X>")); }),
        "multiple text or CDATA segments cannot silently discard a scalar suffix");
    Check(Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<Attachment isAttached=\"false\"/><Attachment isAttached=\"true\"/></Placement>")); }),
        "duplicate attachment blocks cannot hide a later attached object");
    Check(Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<Attachment isAttached=\"false\" isAttached=\"true\"/></Placement>")); }),
        "duplicate attachment flags cannot hide a true value after false");
    Check(Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<Attachment isAttached=\"true\"/></Placement>")); })
        && Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<Attachment/></Placement>")); }),
        "attached objects and attachments with unknown state are explicitly unsupported");
    Check(Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<ObjectProperties><TextureVariation>0</TextureVariation></ObjectProperties>"
        "<ObjectProperties><TextureVariation>1</TextureVariation></ObjectProperties></Placement>")); }),
        "duplicate object property blocks cannot hide unsupported texture variation");
    Check(Rejects([&] { Map::Parse(Replace(xml, "</Placement>", "<ObjectProperties><TextureVariation>16</TextureVariation></ObjectProperties></Placement>")); })
        && Rejects([&] { Map::Parse(Replace(xml, "</PositionRotation>", "</PositionRotation><PositionRotation/>")); }),
        "out-of-range texture variation and duplicate position blocks reject before creation");
    Check(Rejects([&] { Map::Parse("<!DOCTYPE SpoonerPlacements [<!ENTITY external SYSTEM 'file:///never-read'>]>" + xml); })
        && Rejects([&] { Map::Parse(xml + "<Other/>"); }) && Rejects([] { Map::Parse("<Other/>"); })
        && Rejects([&] { Map::Parse(xml.substr(0, xml.size() - 1)); }),
        "DOCTYPE extra roots wrong roots and malformed XML are rejected by the real parser");
    std::string deep = ObjectXml();
    for (int i = 0; i < 34; ++i) deep = "<extra>" + deep + "</extra>";
    Check(Rejects([&] { Map::Parse(Document(ObjectXml() + deep)); }), "excessive XML nesting is rejected by the bounded iterative walk");
    std::string manyNodes = ObjectXml();
    for (int i = 0; i < 50000; ++i) manyNodes += "<extra/>";
    Check(Rejects([&] { Map::Parse(Document(manyNodes)); }), "node-count bound rejects oversized XML structure within the byte limit");
    auto padded = xml; padded.append(Map::MaxBytes - padded.size(), ' ');
    Check(Map::Parse(padded).objects.size() == 1 && Rejects([&] { Map::Parse(padded + " "); }),
        "exact two MiB input is allowed and the next byte is rejected");
    auto embeddedNul = xml; embeddedNul.insert(10, 1, '\0');
    Check(Rejects([] { Map::Parse(""); }) && Rejects([&] { Map::Parse(embeddedNul); }), "empty and embedded-NUL XML input cannot enter the parser");
    std::string maximumXml;
    for (std::size_t i = 0; i < Map::MaxObjects; ++i) maximumXml += ObjectXml();
    Check(Map::Parse(Document(maximumXml)).objects.size() == Map::MaxObjects
        && Rejects([&] { Map::Parse(Document(maximumXml + ObjectXml())); }) && Rejects([] { Map::Parse(Document("")); }),
        "parser accepts exactly 250 objects and rejects 251 or an empty placement list");

    const Map::Plan two{{Object(1), Object(2)}};
    Fixture success; success.Import(two);
    Check(success.owned.size() == 2 && success.pending.empty() && success.requested == 0 && success.backend.alive.size() == 2,
        "successful transaction commits every local handle and clears pending lease state");
    Check(success.backend.requests == std::vector<std::uint32_t>{1, 2} && success.backend.releases == success.backend.requests,
        "every explicitly requested model is released exactly once after successful configuration");
    Check(success.backend.capacitiesReady, "owned and pending vectors reserve their full transaction capacity before the first create");
    Fixture borrowed; borrowed.backend.loaded = {1, 2}; borrowed.Import(two);
    Check(borrowed.backend.requests.empty() && borrowed.backend.releases.empty() && borrowed.owned.size() == 2,
        "models already loaded before import are borrowed without request or release");
    Fixture duplicateModel; duplicateModel.Import(Map::Plan{{Object(1), Object(1)}});
    Check(duplicateModel.backend.requests.size() == 1 && duplicateModel.backend.releases.size() == 1 && duplicateModel.owned.size() == 2,
        "repeated placements can borrow an already loaded model without releasing a foreign lease");
    Fixture invalidModel; invalidModel.backend.invalidAtCheck = 2;
    Check(Rejects([&] { invalidModel.Import(two); }) && invalidModel.backend.validChecks == 2 && invalidModel.backend.creates == 0
        && invalidModel.backend.requests.empty() && invalidModel.pending.empty() && invalidModel.owned.empty(),
        "the complete model preflight rejects a later invalid model before any requests or creations");
    Fixture cancelPreflight; cancelPreflight.backend.cancelAtValidation = 2;
    Check(Rejects([&] { cancelPreflight.Import(two); }) && cancelPreflight.backend.requests.empty() && cancelPreflight.backend.creates == 0,
        "context lost during preflight is checked again before requesting the first model");
    Fixture timeout; timeout.backend.delayedUntilYield = 99;
    Check(Rejects([&] { timeout.Import(Map::Plan{{Object(1)}}); }) && timeout.backend.yields == 5 && timeout.backend.creates == 0
        && timeout.backend.requests == std::vector<std::uint32_t>{1} && timeout.backend.releases == timeout.backend.requests
        && timeout.requested == 0 && timeout.pending.empty(), "five second streaming timeout releases the owned request without creating an object");
    Fixture delayed; delayed.backend.delayedUntilYield = 3; delayed.Import(Map::Plan{{Object(1)}});
    Check(delayed.backend.yields == 3 && delayed.owned.size() == 1 && delayed.requested == 0,
        "streaming yields until the requested model is actually loaded before creation");
    Fixture cancelled; cancelled.backend.loaded = {1}; cancelled.backend.delayedUntilYield = 3; cancelled.backend.cancelAtYield = 1;
    Check(Rejects([&] { cancelled.Import(two); }) && cancelled.backend.creates == 1 && cancelled.backend.removed == 1
        && cancelled.backend.alive.empty() && cancelled.pending.empty() && cancelled.owned.empty() && cancelled.requested == 0
        && cancelled.backend.releases == std::vector<std::uint32_t>{2},
        "cancellation after a yield rolls back earlier pending objects and releases only the requested model");
    Fixture createFailure; createFailure.backend.failCreateAt = 2;
    Check(Rejects([&] { createFailure.Import(two); }) && createFailure.backend.removed == 1 && createFailure.backend.alive.empty()
        && createFailure.pending.empty() && createFailure.requested == 0 && createFailure.owned.empty(),
        "later creation failure rolls back every earlier object without leaking pending handles");
    Fixture configureFailure; configureFailure.backend.rejectConfigure = true;
    Check(Rejects([&] { configureFailure.Import(two); }) && configureFailure.backend.removed == 1
        && configureFailure.backend.alive.empty() && configureFailure.pending.empty() && configureFailure.requested == 0,
        "configuration rejection cleans up the newly created object as well as its model lease");
    Fixture exception; exception.backend.throwConfigure = true;
    Check(Rejects([&] { exception.Import(two); }) && exception.backend.removed == 1 && exception.backend.alive.empty()
        && exception.pending.empty() && exception.requested == 0 && exception.backend.releases == exception.backend.requests,
        "a thrown configuration failure follows the same rollback and release path");
    Fixture cancelCommit; cancelCommit.backend.cancelAtConfigure = 2;
    Check(Rejects([&] { cancelCommit.Import(two); }) && cancelCommit.backend.removed == 2
        && cancelCommit.owned.empty() && cancelCommit.pending.empty() && cancelCommit.backend.alive.empty(),
        "late context change after the last configure refuses commit and cleans every pending object");
    Fixture retained; retained.backend.rejectConfigure = true; retained.backend.refuseRemoval = {1001};
    Check(Rejects([&] { retained.Import(two); }) && retained.pending.size() == 1 && retained.pending[0].handle == 1001
        && retained.backend.alive.size() == 1 && retained.requested == 0,
        "failed cleanup keeps its handle visible for lifecycle retry rather than forgetting the object");
    const auto requestsBefore = retained.backend.requests.size();
    Check(Rejects([&] { retained.Import(Map::Plan{{Object(3)}}); }) && retained.backend.requests.size() == requestsBefore,
        "a transaction with unresolved pending cleanup cannot start another import");
    retained.backend.refuseRemoval.clear(); Map::Cleanup(retained.pending, retained.backend);
    Check(retained.pending.empty() && retained.backend.alive.empty() && retained.backend.removed == 1,
        "lifecycle cleanup can retry and remove the retained failed object later");
    Fixture existing; existing.owned.push_back({777, 99}); existing.backend.alive[777] = 99; existing.backend.failCreateAt = 2;
    Check(Rejects([&] { existing.Import(two); }) && existing.owned.size() == 1 && existing.owned[0].handle == 777
        && existing.backend.alive.size() == 1 && existing.backend.alive[777] == 99,
        "rollback preserves objects owned by earlier successful imports");
    Fixture reused; reused.owned.push_back({777, 99}); reused.backend.alive[777] = 123;
    Map::Cleanup(reused.owned, reused.backend);
    Check(reused.owned.empty() && reused.backend.alive[777] == 123 && reused.backend.removed == 0,
        "cleanup respects a backend identity mismatch without deleting a reused handle");
    Fixture maximum; maximum.backend.loaded = {1}; Map::Plan full;
    full.objects.assign(Map::MaxObjects, Object(1)); maximum.Import(full);
    Check(maximum.owned.size() == Map::MaxObjects && maximum.backend.creates == 250 && maximum.backend.capacitiesReady,
        "maximum size transaction tracks and commits all 250 local objects");
    const auto createsBefore = maximum.backend.creates;
    Check(Rejects([&] { maximum.Import(Map::Plan{{Object(1)}}); }) && maximum.backend.creates == createsBefore,
        "existing ownership participates in the combined 250 object limit before native writes");
    Fixture reserved; reserved.requested = 9;
    Check(Rejects([&] { reserved.Import(two); }) && reserved.backend.requests.empty() && reserved.backend.creates == 0 && reserved.requested == 9,
        "an already requested model lease cannot be overwritten by another transaction");
    bool invalidPlans = true;
    for (int fault = 0; fault < 7; ++fault)
    {
        Fixture invalid; Map::Plan wrong{{Object(1)}};
        switch (fault)
        {
        case 0: wrong.objects.clear(); break;
        case 1: wrong.objects.assign(Map::MaxObjects + 1, Object(1)); break;
        case 2: wrong.objects[0].model = 0; break;
        case 3: wrong.objects[0].x = std::numeric_limits<float>::quiet_NaN(); break;
        case 4: wrong.objects[0].yaw = std::numeric_limits<float>::infinity(); break;
        case 5: wrong.objects[0].z = 1000001.f; break;
        case 6: wrong.objects[0].opacity = 256; break;
        }
        invalidPlans &= Rejects([&] { invalid.Import(wrong); }) && invalid.backend.validChecks == 0
            && invalid.backend.requests.empty() && invalid.backend.creates == 0;
    }
    Check(invalidPlans, "programmatically constructed plans undergo the same count finite model coordinate and opacity validation before any backend access");
    bool variants = true;
    for (int variation=0;variation<=15;++variation)
        variants &= Map::Parse(Replace(xml,"</Placement>","<ObjectProperties><TextureVariation>"+std::to_string(variation)+"</TextureVariation></ObjectProperties></Placement>")).objects[0].textureVariation==variation;
    Check(variants,"XML object texture variants 0 through 15 are preserved without changing other placement fields");
    Check(first.textureVariation==0,"legacy XML with no texture field preserves the creation default");
    Check(Rejects([&]{Map::Parse(Replace(xml,"</Placement>","<ObjectProperties><TextureVariation>-1</TextureVariation></ObjectProperties></Placement>"));})
        && Rejects([&]{Map::Parse(Replace(xml,"</Placement>","<ObjectProperties><TextureVariation>NaN</TextureVariation></ObjectProperties></Placement>"));}),
        "negative and nonnumeric texture variants are rejected by the actual XML parser");
    Fixture invalidTint;auto invalidTintPlan=Map::Plan{{Object(1)}};invalidTintPlan.objects[0].textureVariation=16;
    Check(Rejects([&]{invalidTint.Import(invalidTintPlan);})&&invalidTint.backend.validChecks==0,"programmatic invalid texture is rejected before model requests and object creation");
    int reads=0,writes=0,live=3;
    auto getTint=[&]{++reads;return live;};auto setTint=[&](int value){++writes;live=value;};
    Check(Map::ApplyTexture(0,[]{return true;},getTint,setTint)&&reads==0&&writes==0,"default texture retains the previous import path without requiring new model support");
    Check(Map::ApplyTexture(15,[]{return true;},getTint,setTint)&&live==15&&reads==2&&writes==1,"nondefault texture uses the real helper with preflight and confirmed readback");
    reads=writes=0;
    Check(!Map::ApplyTexture(4,[]{return false;},getTint,setTint)&&reads==0&&writes==0,"changed or nonlocal identity blocks all texture natives");
    int currentChecks=0;
    Check(!Map::ApplyTexture(4,[&]{return ++currentChecks==1;},getTint,setTint)&&writes==0,"identity loss between texture read and write prevents mutation");
    reads=writes=0;live=-1;
    Check(!Map::ApplyTexture(4,[]{return true;},getTint,setTint)&&writes==0,"unsupported model tint getter is not clamped to a fabricated palette value");
    live=2;reads=0;
    Check(!Map::ApplyTexture(4,[]{return true;},getTint,[&](int){++writes;})&&reads==2,"refused texture setter is detected by readback instead of announcing success");
    currentChecks=0;live=2;
    Check(!Map::ApplyTexture(5,[&]{return ++currentChecks<3;},getTint,setTint),"identity loss immediately after texture mutation reports failure to the transaction");
    reads=writes=0;
    Check(!Map::ApplyTexture(16,[]{return true;},getTint,setTint)&&!Map::ApplyTexture(-1,[]{return true;},getTint,setTint)&&reads==0&&writes==0,"out-of-range texture requests perform no getters or setters");
}
