// Ten racer name tags (HUD object row 0x1B; the tags use rows 0x1C..0x25 and the hash tables at
// 0x00B751A8, 0x48 bytes each; 16-byte aligned blocks of 0xEC bytes). Reset gives each active racer
// its tag. SetParams hands each tag the first unused parameter record whose racer or
// second key matches the tag's; tags that get none get a cleared record.
//
// g_HUDNameTagHashes and the record offsets' names are
// descriptive.
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "HUDObject_NameTag.h"
#include "HUDObject_NameTagGroup.h"

#include "NameTagSumoToolHashes.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class RacerInfo;

extern const HUD::NameTagSumoToolHashes g_HUDNameTagHashes[10];    // 0x00B751A8
// sprite indices of the name-tag parts, one record per racer slot (each field steps by 1)
const HUD::NameTagSumoToolHashes g_HUDNameTagHashes[10] =
{
	{ 0x44, 0x3A, 0x4E, 0x58, 0x62, 0x6C, 0x26, 0x30, 0x76, 0x80, 0x94, 0x9E, 0xA8, 0xB2, 0xBC, 0xD0, 0xC6, 0x8A },
	{ 0x45, 0x3B, 0x4F, 0x59, 0x63, 0x6D, 0x27, 0x31, 0x77, 0x81, 0x95, 0x9F, 0xA9, 0xB3, 0xBD, 0xD1, 0xC7, 0x8B },
	{ 0x46, 0x3C, 0x50, 0x5A, 0x64, 0x6E, 0x28, 0x32, 0x78, 0x82, 0x96, 0xA0, 0xAA, 0xB4, 0xBE, 0xD2, 0xC8, 0x8C },
	{ 0x47, 0x3D, 0x51, 0x5B, 0x65, 0x6F, 0x29, 0x33, 0x79, 0x83, 0x97, 0xA1, 0xAB, 0xB5, 0xBF, 0xD3, 0xC9, 0x8D },
	{ 0x48, 0x3E, 0x52, 0x5C, 0x66, 0x70, 0x2A, 0x34, 0x7A, 0x84, 0x98, 0xA2, 0xAC, 0xB6, 0xC0, 0xD4, 0xCA, 0x8E },
	{ 0x49, 0x3F, 0x53, 0x5D, 0x67, 0x71, 0x2B, 0x35, 0x7B, 0x85, 0x99, 0xA3, 0xAD, 0xB7, 0xC1, 0xD5, 0xCB, 0x8F },
	{ 0x4A, 0x40, 0x54, 0x5E, 0x68, 0x72, 0x2C, 0x36, 0x7C, 0x86, 0x9A, 0xA4, 0xAE, 0xB8, 0xC2, 0xD6, 0xCC, 0x90 },
	{ 0x4B, 0x41, 0x55, 0x5F, 0x69, 0x73, 0x2D, 0x37, 0x7D, 0x87, 0x9B, 0xA5, 0xAF, 0xB9, 0xC3, 0xD7, 0xCD, 0x91 },
	{ 0x4C, 0x42, 0x56, 0x60, 0x6A, 0x74, 0x2E, 0x38, 0x7E, 0x88, 0x9C, 0xA6, 0xB0, 0xBA, 0xC4, 0xD8, 0xCE, 0x92 },
	{ 0x4D, 0x43, 0x57, 0x61, 0x6B, 0x75, 0x2F, 0x39, 0x7F, 0x89, 0x9D, 0xA7, 0xB1, 0xBB, 0xC5, 0xD9, 0xCF, 0x93 }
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
		m_tags[0] = new (0x10) HUDObject_NameTag("NameTag0", index, HUD::HUD_OBJ_OPPONENT_MARKER0, g_HUDNameTagHashes[0]);
		m_tags[1] = new (0x10) HUDObject_NameTag("NameTag1", index, HUD::HUD_OBJ_OPPONENT_MARKER1, g_HUDNameTagHashes[1]);
		m_tags[2] = new (0x10) HUDObject_NameTag("NameTag2", index, HUD::HUD_OBJ_OPPONENT_MARKER2, g_HUDNameTagHashes[2]);
		m_tags[3] = new (0x10) HUDObject_NameTag("NameTag3", index, HUD::HUD_OBJ_OPPONENT_MARKER3, g_HUDNameTagHashes[3]);
		m_tags[4] = new (0x10) HUDObject_NameTag("NameTag4", index, HUD::HUD_OBJ_OPPONENT_MARKER4, g_HUDNameTagHashes[4]);
		m_tags[5] = new (0x10) HUDObject_NameTag("NameTag5", index, HUD::HUD_OBJ_OPPONENT_MARKER5, g_HUDNameTagHashes[5]);
		m_tags[6] = new (0x10) HUDObject_NameTag("NameTag6", index, HUD::HUD_OBJ_OPPONENT_MARKER6, g_HUDNameTagHashes[6]);
		m_tags[7] = new (0x10) HUDObject_NameTag("NameTag7", index, HUD::HUD_OBJ_OPPONENT_MARKER7, g_HUDNameTagHashes[7]);
		m_tags[8] = new (0x10) HUDObject_NameTag("NameTag8", index, HUD::HUD_OBJ_OPPONENT_MARKER8, g_HUDNameTagHashes[8]);
		m_tags[9] = new (0x10) HUDObject_NameTag("NameTag9", index, HUD::HUD_OBJ_OPPONENT_MARKER9, g_HUDNameTagHashes[9]);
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
		if (static_cast<int>(index) >= 0 && index < 10)
		{
			m_tags[index]->SetName(name);
		}
	}

	void HUDObject_NameTagGroup::ResetTags()
	{
		for (unsigned int i = 0; i < 10; ++i)
		{
			m_tags[i]->Refresh();
		}
	}

	void HUDObject_NameTagGroup::SetTagValues(unsigned int index, int info, int name)
	{
		if (static_cast<int>(index) >= 0 && index < 10)
		{
			m_tags[index]->SetRacerInfo(info, reinterpret_cast<const char*>(name));
		}
	}

	void HUDObject_NameTagGroup::UpdateRacer(Racer* racer)
	{
		for (unsigned int i = 0; i < 10; ++i)
		{
			if (m_tags[i]->m_pRacer == racer)
			{
				m_tags[i]->SetRacer(racer);
				return;
			}
		}
	}
}
