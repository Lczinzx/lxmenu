#pragma once
#include <map>
#include <array>
#ifndef TRUE
#define TRUE 1
#endif
namespace PED {
inline std::map<int,std::array<int,3>> components;
inline std::map<int,std::array<int,2>> props;
inline int writes=0,clears=0;
inline int GET_PED_DRAWABLE_VARIATION(int,int id){return components[id][0];}
inline int GET_PED_TEXTURE_VARIATION(int,int id){return components[id][1];}
inline int GET_PED_PALETTE_VARIATION(int,int id){return components[id][2];}
inline int GET_NUMBER_OF_PED_DRAWABLE_VARIATIONS(int,int){return 5;}
inline int GET_NUMBER_OF_PED_TEXTURE_VARIATIONS(int,int,int){return 3;}
inline int GET_PED_PROP_INDEX(int,int id,int){return props[id][0];}
inline int GET_PED_PROP_TEXTURE_INDEX(int,int id){return props[id][1];}
inline int GET_NUMBER_OF_PED_PROP_DRAWABLE_VARIATIONS(int,int){return 5;}
inline int GET_NUMBER_OF_PED_PROP_TEXTURE_VARIATIONS(int,int,int){return 3;}
inline void SET_PED_COMPONENT_VARIATION(int,int id,int d,int t,int p){components[id]={d,t,p};++writes;}
inline void SET_PED_PROP_INDEX(int,int id,int d,int t,int,int){props[id]={d,t};++writes;}
inline void CLEAR_PED_PROP(int,int id,int){props[id]={-1,-1};++clears;}
inline void CLEAR_ALL_PED_PROPS(int,int){++clears;}
}
