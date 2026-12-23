// Ten racer name tags (HUD object row 0x1B; the tags use rows 0x1C..0x25). Reset gives each active racer
// its tag. SetParams hands each tag the first unused parameter record whose racer or
// second key matches the tag's; tags that get none get a cleared record.
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "HUDObject_NameTag.h"
#include "HUDObject_NameTagGroup.h"
#include "NameTagSumoToolHashes.h"
#include "SlMemory/Common/SlMemory.h"
#include "VehicleAudioTweaks.h"

class RacerInfo;

extern const HUD::NameTagSumoToolHashes g_HUDNameTagHashes[10];  // 0x00B751A8
// sprite indices of the name-tag parts, one record per racer slot (each field steps by 1)
const HUD::NameTagSumoToolHashes g_HUDNameTagHashes[10] =
{
	{ 68, 58, 78, 88, 98, 108, 38, 48, 118, 128, 148, 158, 168, 178, 188, 208, 198, 138 },
	{ 69, 59, 79, 89, 99, 109, 39, 49, 119, 129, 149, 159, 169, 179, 189, 209, 199, 139 },
	{ 70, 60, 80, 90, 100, 110, 40, 50, 120, 130, 150, 160, 170, 180, 190, 210, 200, 140 },
	{ 71, 61, 81, 91, 101, 111, 41, 51, 121, 131, 151, 161, 171, 181, 191, 211, 201, 141 },
	{ 72, 62, 82, 92, 102, 112, 42, 52, 122, 132, 152, 162, 172, 182, 192, 212, 202, 142 },
	{ 73, 63, 83, 93, 103, 113, 43, 53, 123, 133, 153, 163, 173, 183, 193, 213, 203, 143 },
	{ 74, 64, 84, 94, 104, 114, 44, 54, 124, 134, 154, 164, 174, 184, 194, 214, 204, 144 },
	{ 75, 65, 85, 95, 105, 115, 45, 55, 125, 135, 155, 165, 175, 185, 195, 215, 205, 145 },
	{ 76, 66, 86, 96, 106, 116, 46, 56, 126, 136, 156, 166, 176, 186, 196, 216, 206, 146 },
	{ 77, 67, 87, 97, 107, 117, 47, 57, 127, 137, 157, 167, 177, 187, 197, 217, 207, 147 }
};

namespace HUD
{
	namespace
	{
		const unsigned int kNumTags = 10;
	}

	HUDObject_NameTagGroup::HUDObject_NameTagGroup(unsigned int index)
		: HUDObject("NameTagGroup", index, HUD::HUD_OBJ_OPPONENT_MARKERS,
			HUDHash_None, HUDHash_None,
			HUDHash_None, HUDHash_None)
	{
		m_tags[0] = 0;
		m_tags[1] = 0;
		m_tags[2] = 0;
		m_tags[3] = 0;
		m_tags[4] = 0;
		m_tags[5] = 0;
		m_tags[6] = 0;
		m_tags[7] = 0;
		m_tags[8] = 0;
		m_tags[9] = 0;
		m_tags[0] = new (16) HUDObject_NameTag("NameTag0", index, HUD::HUD_OBJ_OPPONENT_MARKER0, g_HUDNameTagHashes[0]);
		m_tags[1] = new (16) HUDObject_NameTag("NameTag1", index, HUD::HUD_OBJ_OPPONENT_MARKER1, g_HUDNameTagHashes[1]);
		m_tags[2] = new (16) HUDObject_NameTag("NameTag2", index, HUD::HUD_OBJ_OPPONENT_MARKER2, g_HUDNameTagHashes[2]);
		m_tags[3] = new (16) HUDObject_NameTag("NameTag3", index, HUD::HUD_OBJ_OPPONENT_MARKER3, g_HUDNameTagHashes[3]);
		m_tags[4] = new (16) HUDObject_NameTag("NameTag4", index, HUD::HUD_OBJ_OPPONENT_MARKER4, g_HUDNameTagHashes[4]);
		m_tags[5] = new (16) HUDObject_NameTag("NameTag5", index, HUD::HUD_OBJ_OPPONENT_MARKER5, g_HUDNameTagHashes[5]);
		m_tags[6] = new (16) HUDObject_NameTag("NameTag6", index, HUD::HUD_OBJ_OPPONENT_MARKER6, g_HUDNameTagHashes[6]);
		m_tags[7] = new (16) HUDObject_NameTag("NameTag7", index, HUD::HUD_OBJ_OPPONENT_MARKER7, g_HUDNameTagHashes[7]);
		m_tags[8] = new (16) HUDObject_NameTag("NameTag8", index, HUD::HUD_OBJ_OPPONENT_MARKER8, g_HUDNameTagHashes[8]);
		m_tags[9] = new (16) HUDObject_NameTag("NameTag9", index, HUD::HUD_OBJ_OPPONENT_MARKER9, g_HUDNameTagHashes[9]);
	}

	HUDObject_NameTagGroup::~HUDObject_NameTagGroup()
	{
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			if (m_tags[i] != 0)
			{
				delete m_tags[i];
			}
			m_tags[i] = 0;
		}
	}

	// every tag is reset and hidden, then each active racer's tag gets its racer and is shown
	void HUDObject_NameTagGroup::Reset()
	{
		HUDObject::Reset();
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			if (m_tags[i] != 0)
			{
				m_tags[i]->Reset();
				m_tags[i]->Hide(1);
			}
		}
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			if (i >= 10)
			{
				return;
			}
			if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
			{
				Racer* const racer = RaceHandler::m_ppCar[i];
				if (racer != 0)
				{
					m_tags[i]->SetRacer(racer);
					m_tags[i]->Show(1);
				}
			}
		}
	}

	void HUDObject_NameTagGroup::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			if (i >= 10)
			{
				return;
			}
			if (m_tags[i] != 0)
			{
				m_tags[i]->Update(deltaTime);
			}
		}
	}

	void HUDObject_NameTagGroup::Hide(unsigned int immediate)
	{
		HUDObject::Hide(immediate);
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			m_tags[i]->Hide(immediate);
		}
	}

	// only the tags that are created come back
	void HUDObject_NameTagGroup::Show(unsigned int immediate)
	{
		HUDObject::Show(immediate);
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			if (m_tags[i]->m_on != 0)
			{
				m_tags[i]->Show(immediate);
			}
		}
	}

	void HUDObject_NameTagGroup::Enable()
	{
		m_on = 1;
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			m_tags[i]->Enable();
		}
	}

	void HUDObject_NameTagGroup::Disable()
	{
		m_on = 0;
		Hide(1);
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			m_tags[i]->Disable();
		}
	}

	void HUDObject_NameTagGroup::SetParams(const NameTagParams* params, unsigned int count)
	{
		if (m_on == 0 || params == 0 || count == 0)
		{
			return;
		}
		if (count > kNumTags)
		{
			count = kNumTags;  // not in the original: used has no more
		}
		HUDObject_NameTag** const tags = m_tags;
		int used[kNumTags];
		int given[kNumTags];
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			used[i] = 0;
		}
		for (unsigned int tag = 0; tag < kNumTags; ++tag)
		{
			given[tag] = 0;
			for (unsigned int i = 0; i < count; ++i)
			{
				HUDObject_NameTag* const nameTag = tags[tag];
				Racer* const racer = params[i].m_pRacer;
				RacerInfo* const key = params[i].m_pRacerInfo;
				if (((racer != 0 && racer == nameTag->m_pRacer) || (key != 0 && key == nameTag->m_pRacerInfo)) &&
					nameTag->m_on != 0 && used[i] == 0 && given[tag] == 0)
				{
					nameTag->SetParams(params[i]);
					given[tag] = 1;
					used[i] = 1;
				}
			}
		}
		static NameTagParams defaultParams;
		for (unsigned int tag = 0; tag < kNumTags; ++tag)
		{
			if (given[tag] == 0)
			{
				tags[tag]->SetParams(defaultParams);
			}
		}
	}

	void HUDObject_NameTagGroup::SetName(unsigned int index, const char* name)
	{
		if (static_cast<int>(index) >= 0 && index < kNumTags)
		{
			m_tags[index]->SetName(name);
		}
	}

	void HUDObject_NameTagGroup::ResetTags()
	{
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			m_tags[i]->Refresh();
		}
	}

	void HUDObject_NameTagGroup::SetRacerInfo(unsigned int index, RacerInfo* info, const char* name)
	{
		if (static_cast<int>(index) >= 0 && index < kNumTags)
		{
			m_tags[index]->SetRacerInfo(info, name);
		}
	}

	void HUDObject_NameTagGroup::UpdateRacer(Racer* racer)
	{
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			if (m_tags[i]->m_pRacer == racer)
			{
				m_tags[i]->SetRacer(racer);
				return;
			}
		}
	}
}
