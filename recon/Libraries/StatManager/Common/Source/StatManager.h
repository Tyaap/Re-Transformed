#pragma once
#include "SeCore/Common/Se_TDataArray.h"

class Stat_Base;
class Stat_BaseParams;

class StatManager
{
public:
    int Add(const ::Stat_BaseParams&);  // 0x004EBAE0
    Stat_Base * Get(unsigned int, int*);  // 0x004EBBE0 [callgraph2]
    Stat_Base * GetByIndex(unsigned int);  // 0x004EBC30 [callgraph3]
    void Pause(int);  // 0x004EBC50
    static Stat_Base * CreateStat(const ::Stat_BaseParams&);  // 0x004EBE90

    Se_TDataArray<Stat_Base*> m_stats; // +0x0
};
