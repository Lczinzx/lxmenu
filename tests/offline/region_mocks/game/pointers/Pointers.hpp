#pragma once
namespace YimMenu {
struct SimulatedPatch{bool applied=false;void Apply(){applied=true;}void Restore(){applied=false;}};
struct SimulatedPointers{
 int region=1;int* RegionCode=&region;
 SimulatedPatch first,second;
 SimulatedPatch* SetJoinRequestPoolTypePatch=&first;
 SimulatedPatch* HandleJoinRequestIgnorePoolPatch=&second;
};
inline SimulatedPointers Pointers;
}
