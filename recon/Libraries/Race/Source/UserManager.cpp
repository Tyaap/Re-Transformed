// The four local users (0xAD0 bytes each; the first word is the pad device, -1 for a free slot)
// and how many are in use. A user is found by its device or takes the first free slot; the master
// pad's user owns the progression awards in the modes 0, 4 and 5.
//
// kUser_Device, kUser_Stats and the member names are
// descriptive.
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/StatManager/Common/Source/StatManager.h"
#include "Libraries/StatManager/Common/Source/StatSimple.h"
#include "User.h"
#include "UserManager.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/StatData/Common/Source/StatSimple_Params.h"
#include "SlMemory/Common/SlMemory.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kNumUsers = 4;
	const unsigned int kMaxDevice = 6;
	const unsigned int kNoDevice = 0xFFFFFFFF;
}

UserManager::UserManager()
{
	m_numUsers = 0;
}

UserManager::~UserManager()
{
}

void UserManager::Update()
{
	for (unsigned int i = 0; i < kNumUsers; ++i)
	{
		if (m_users[i].m_device != kNoDevice)
		{
			m_users[i].Update();
		}
	}
}

// the user of a pad device; a new device takes the first free slot (as a guest unless it is the
// master pad)
::User* UserManager::FindOrAddUser(unsigned int device)
{
	if (device > kMaxDevice)
	{
		return 0;
	}
	unsigned int freeSlot = kNoDevice;
	for (unsigned int i = 0; i < kNumUsers; ++i)
	{
		const unsigned int slotDevice = m_users[i].m_device;
		if (slotDevice == device)
		{
			return &m_users[i];
		}
		if (slotDevice == kNoDevice && freeSlot == kNoDevice)
		{
			freeSlot = i;
		}
	}
	if (freeSlot == kNoDevice)
	{
		return 0;
	}
	::User* const user = &m_users[freeSlot];
	user->m_device = device;
	user->Initialise(device != cFrontEndManager::m_MasterPlayerDevice);
	++m_numUsers;
	return user;
}

// each user's stats from a worksheet: the value object's current value, with the low 24 bits cleared when the column has a ResetThresh, and
// without the award flags
void UserManager::ResetStats(unsigned int count, Worksheet* sheet)
{
	for (unsigned int u = 0; u < kNumUsers; ++u)
	{
		StatManager* const stats = &m_users[u].m_stats;
		for (unsigned int i = 0; i < count; ++i)
		{
			Stat_Base* const stat = stats->GetByIndex(i);
			if (stat == 0)
			{
				continue;
			}
			Column* const column = sheet->GetColumnByIndex(i);
			if (column == 0)
			{
				continue;
			}
			unsigned int value;
			stat->m_pParams->GetValue(&value);
			if (column->GetInt("ResetThresh", 0) != 0)
			{
				value &= 0xFF000000;
			}
			value = value & ~GameManager::m_sAnyAward & ~GameManager::m_sNewAward;
			static_cast<StatSimple*>(stat)->m_params.m_value = value;
		}
	}
}

void UserManager::UpdateProgression()
{
	if (GetGameMode() != eGameMode_TimeAttack && GetGameMode() != eGameMode_WorldTour && GetGameMode() != eGameMode_GrandPrix)
	{
		return;
	}
	for (unsigned int i = 0; i < kNumUsers; ++i)
	{
		if (m_users[i].m_device == cFrontEndManager::m_MasterPlayerDevice)
		{
			m_users[i].UpdateProgressionAwards();
			return;
		}
	}
}

::User* UserManager::GetMasterPadUser()
{
	for (unsigned int i = 0; i < kNumUsers; ++i)
	{
		if (m_users[i].m_device == cFrontEndManager::m_MasterPlayerDevice)
		{
			return &m_users[i];
		}
	}
	return 0;
}

// the entry point the game calls; the body is FindOrAddUser
::User* UserManager::GetOrAddUser(unsigned int device)
{
	return FindOrAddUser(device);
}

// InitStats gives every user one simple stat (starting at 0) per column of the stats workbook's
// "Sheet1" (the column's name names the stat) and returns the
// column count (0 without the sheet). PauseStats pauses (1) or resumes (0) every user's stats
// through a copy of the user's stat manager.
unsigned int UserManager::InitStats(Worksheet** sheet)
{
	Worksheet* const stats = GameDatabase::m_StickersExcelData.GetWorksheet("Sheet1");
	*sheet = stats;
	if (stats == 0)
	{
		return 0;
	}
	const unsigned int count = stats->m_columnCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		Column* const column = stats->GetColumnByIndex(i);
		if (column == 0)
		{
			continue;
		}
		const SlStringT<char> name(column->m_name);
		StatSimple_Params params(name, 0);
		for (unsigned int u = 0; u < kNumUsers; ++u)
		{
			m_users[u].m_stats.Add(params);
		}
	}
	return count;
}

void UserManager::PauseStats(unsigned int pause)
{
	for (unsigned int u = 0; u < kNumUsers; ++u)
	{
		StatManager stats(m_users[u].m_stats);
		stats.Pause(static_cast<int>(pause));
	}
}
