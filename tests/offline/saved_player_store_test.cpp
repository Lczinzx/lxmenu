#include <nlohmann/json.hpp>
#include "game/backend/SavedPlayerStore.hpp"
#include <atomic>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace YimMenu;
void Check(bool value, const char* text) { if (!value) throw std::runtime_error(text); std::cout << "PASS " << text << '\n'; }
int main()
{
    SavedPlayerStore store;
    SavedPlayerData data; data.m_Name = "João Silva";
    constexpr auto rid = UINT64_MAX;
    Check(!store.Add(0,data), "saved store refuses zero Rockstar ID");
    Check(store.Add(rid,data), "saved store preserves unsigned 64-bit IDs");
    auto original = store.Find(rid).value();
    Check(!store.Add(rid,{}), "duplicate add preserves original record");
    auto snapshot = store.Snapshot(); snapshot.at(rid).m_Name = "copy";
    Check(store.Find(rid)->m_Name == data.m_Name, "snapshot mutation does not modify saved records");
    FetchedPlayerData fetched; fetched.m_GameState = FetchedPlayerData::GameState::PUBLIC;
    fetched.m_MissionId = "id"; fetched.m_MissionName = "Mission";
    Check(store.UpdateFetched(rid,original.generation,fetched).has_value(), "presence update accepts matching record identity");
    Check(store.Edit(rid,original.generation,"New",true), "stored fields can be edited on current record");
    Check(store.Find(rid)->m_FetchedData->m_GameState == fetched.m_GameState, "name and tracking edits preserve fetched presence");
    store.Edit(rid,original.generation,std::nullopt,false);
    Check(store.Find(rid)->m_Name=="New"&&!store.Find(rid)->m_TrackPlayer,"tracking-only edit cannot overwrite the current saved name");
    store.Edit(rid,original.generation,"New",std::nullopt);
    Check(!store.Find(rid)->m_TrackPlayer,"name-only edit cannot overwrite the current tracking preference");
    store.Edit(rid,original.generation,std::nullopt,true);
    fetched.m_MissionName.reset(); store.UpdateFetched(rid,original.generation,fetched);
    Check(store.Find(rid)->m_FetchedData->m_MissionName == "Mission", "missing mission label preserves matching mission metadata");
    fetched.m_MissionId = "another"; store.UpdateFetched(rid,original.generation,fetched);
    Check(!store.Find(rid)->m_FetchedData->m_MissionName, "mission label is not copied onto a different mission");
    store.Add(42,{});
    Check(!store.ChangeId(rid,42,original.generation), "ID collision does not merge or erase records");
    Check(store.Find(rid)&&store.Find(42), "both IDs survive a rejected ID collision");
    Check(!store.ChangeId(rid,0,original.generation), "ID editing refuses zero");
    Check(store.ChangeId(rid,100,original.generation), "valid ID replacement keeps the saved fields");
    auto renamed = store.Find(100).value();
    Check(!store.Find(rid)&&renamed.m_Name=="New"&&renamed.m_TrackPlayer, "ID replacement retains name and tracking preference");
    Check(renamed.generation!=original.generation&&!renamed.m_FetchedData, "ID replacement invalidates old presence identity");
    Check(!store.UpdateFetched(rid,original.generation,fetched), "late presence for the previous ID is discarded");
    Check(!store.Remove(100,original.generation), "stale editor cannot remove replacement record");
    Check(store.Remove(100,renamed.generation), "current editor can remove selected record");
    Check(store.Add(100,data), "same account can be added again after removal");
    Check(!store.UpdateFetched(100,renamed.generation,fetched), "old response cannot update a recreated account");
    Check(!store.Edit(100,renamed.generation,"stale",false), "stale editor cannot overwrite recreated account fields");
    const auto beforeJoin=store.Find(100).value();
    Check(store.RenameOnJoin(100,"Online name")->m_Name==data.m_Name, "join rename returns an owned previous snapshot");
    Check(store.Find(100)->generation==beforeJoin.generation, "join name refresh preserves record identity");
    Check(!store.RenameOnJoin(999,"absent"), "unknown joining player is not implicitly saved");

    SavedPlayerStore filters;
    SavedPlayerData a; a.m_Name="João Silva";a.m_TrackPlayer=true;filters.Add(12,a);
    a.m_Name="Álvaro";a.m_TrackPlayer=false;filters.Add(23,a);filters.Add(24,a);
    auto fr=filters.Find(23).value();fetched.m_GameState=FetchedPlayerData::GameState::PUBLIC;
    filters.UpdateFetched(23,fr.generation,fetched);
    fr=filters.Find(24).value();filters.UpdateFetched(24,fr.generation,fetched);
    const auto records=filters.Snapshot();
    Check(FilterSavedPlayers(records,"SILVA joao",false,false)==std::vector<std::uint64_t>{12}, "filter matches multiple words with Portuguese accents");
    Check(FilterSavedPlayers(records,"2",false,false)==std::vector<std::uint64_t>({23,24,12}), "search can match Rockstar ID substrings");
    Check(FilterSavedPlayers(records,"",true,false)==std::vector<std::uint64_t>({23,24}), "online-only filter hides unavailable presence");
    Check(FilterSavedPlayers(records,"",false,true)==std::vector<std::uint64_t>{12}, "tracked-only filter retains tracked offline players");
    Check(FilterSavedPlayers(records,"",true,true).empty(), "online and tracked filters combine");
    Check(FilterSavedPlayers(records,"",false,false)==std::vector<std::uint64_t>({23,24,12}), "status, normalized name and full ID give deterministic ordering");
    const auto serialized=nlohmann::json(static_cast<const SavedPlayerData&>(records.at(12)));
    Check(serialized.size()==3&&!serialized.contains("generation")&&!serialized.contains("m_FetchedData"), "saved JSON keeps the original three-field schema");

    std::atomic<bool> consistent{true};
    std::vector<std::thread> workers;
    for (int worker=0;worker<4;++worker) workers.emplace_back([&,worker] {
        for(int i=0;i<1000;++i) {
            const std::uint64_t id=1000+worker;
            store.Add(id,data);auto row=store.Find(id);
            if(!row) {consistent=false;continue;}
            store.Edit(id,row->generation,std::to_string(worker),true);
            store.UpdateFetched(id,row->generation,fetched);
            const auto copy=store.Snapshot();
            if(!copy.contains(id))consistent=false;
            store.Remove(id,row->generation);
        }
    });
    for(auto& worker:workers)worker.join();
    Check(consistent,"concurrent additions, reads, edits, presence updates and removal keep owned snapshots valid");
    Check(store.Snapshot().size()==2,"concurrent worker removal preserves unrelated records");
}
