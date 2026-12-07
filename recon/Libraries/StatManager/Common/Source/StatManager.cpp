// The manager keeps its stats in a Se_TDataArray. Get finds the stat
// whose hash is `hash` and optionally reports its index; GetByIndex returns the stat at an index, or
// 0 beyond the end. Add creates a stat from its parameters (by their type: 1 a drift total, 2 a timer,
// 3 a simple stat) and appends it, growing the storage first (16-byte aligned); it returns 5 when the
// type is unknown (the null stat is added all the same). Pause sets or clears the paused flag (m_flag)
// of every enabled stat.
// The names Add, Pause, CreateStat and the error value are descriptive.
#include "StatDriftTotal.h"
#include "StatManager.h"
#include "StatSimple.h"
#include "StatTimer.h"

#include "Libraries/StatData/Common/Source/Stat_BaseParams.h"
#include "SlMemory/Common/SlMemory.h"

namespace
{
	const int kAddError_UnknownType = 5;
}

Stat_Base* StatManager::Get(unsigned int hash, int* index)
{
	for (unsigned int i = 0; i < m_stats.GetSize(); ++i)
	{
		Stat_Base* const stat = m_stats[i];
		const unsigned int statHash = stat->GetHash();
		if (statHash == hash)
		{
			if (index != 0)
			{
				*index = static_cast<int>(i);
			}
			return m_stats[i];
		}
	}
	return 0;
}

Stat_Base* StatManager::GetByIndex(unsigned int index)
{
	if (m_stats.GetSize() < index + 1)
	{
		return 0;
	}
	return m_stats[index];
}

Stat_Base* StatManager::CreateStat(const ::Stat_BaseParams& params)
{
	::Stat_BaseParams* const source = const_cast<::Stat_BaseParams*>(&params);
	switch (params.m_type)
	{
	case ::Stat_BaseParams::kStatType_DriftTotal:
		return new StatDriftTotal(source);
	case ::Stat_BaseParams::kStatType_Timer:
		return new StatTimer(source);
	case ::Stat_BaseParams::kStatType_Simple:
		return new StatSimple(source);
	}
	return 0;
}

int StatManager::Add(const ::Stat_BaseParams& params)
{
	int result = 0;
	Stat_Base* const stat = CreateStat(params);
	if (stat == 0)
	{
		result = kAddError_UnknownType;
	}
	m_stats.Add(stat);
	return result;
}

void StatManager::Pause(int pause)
{
	if (pause == 1)
	{
		for (unsigned int i = 0; i < m_stats.GetSize(); ++i)
		{
			if (m_stats[i]->m_enabled != 0)
			{
				m_stats[i]->m_flag = 1;
			}
		}
	}
	else if (pause == 0)
	{
		for (unsigned int i = 0; i < m_stats.GetSize(); ++i)
		{
			if (m_stats[i]->m_enabled != 0)
			{
				m_stats[i]->m_flag = 0;
			}
		}
	}
}
