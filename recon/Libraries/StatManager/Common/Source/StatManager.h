#pragma once
#include "SeCore/Common/Se_TDataArray.h"

class Stat_Base;
class Stat_BaseParams;

class StatManager
{
public:
	int Add(const Stat_BaseParams& params);  // 0x004EBAE0
	Stat_Base* Get(unsigned int hash, int* index);  // 0x004EBBE0
	Stat_Base* GetByIndex(unsigned int index);  // 0x004EBC30
	void SetPauseState(int pause);  // 0x004EBC50
	static Stat_Base* CreateStat(const Stat_BaseParams& params);  // 0x004EBE90

	Se_TDataArray<Stat_Base*> m_stats; // +0x0
};
