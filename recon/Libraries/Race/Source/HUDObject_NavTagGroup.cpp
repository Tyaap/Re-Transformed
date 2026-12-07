// Four navigation tags (HUD object row 0x14F; the tags use rows 0x150..0x15F, 16-byte aligned
// blocks) that follow the group: reset, update, show / hide, enable / disable are passed on to
// each of them.
// kTag* names are descriptive; the tags are created with
// the names "NameTag0".."NameTag3".
#include "Libraries/Race/Source/HUDObject_NameTag.h"
#include "HUDObject_NavTagGroup.h"
#include "NavTagParams.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const unsigned int kNumTags = 4;
	}

	HUDObject_NavTagGroup::HUDObject_NavTagGroup(unsigned int index)
		: HUDObject("NavTagGroup", index, HUD::HUD_OBJ_MISSION_MARKER,
			HUDHash_None, HUDHash_None,
			HUDHash_None, HUDHash_None)
	{
		m_tags[0] = 0;
		m_tags[1] = 0;
		m_tags[2] = 0;
		m_tags[3] = 0;
		m_tags[0] = new (0x10) HUDObject_NavTag("NameTag0", index, HUD::HUD_OBJ_MARKER_GROUP_1, HUD::HUD_OBJ_IMAGE_1,
			HUD::HUD_OBJ_MARKER_1, HUD::HUD_OBJ_MARKER_5);
		m_tags[1] = new (0x10) HUDObject_NavTag("NameTag1", index, HUD::HUD_OBJ_MISSION_GROUP_2, HUD::HUD_OBJ_IMAGE_3,
			HUD::HUD_OBJ_MARKER_2, HUD::HUD_OBJ_MARKER_6);
		m_tags[2] = new (0x10) HUDObject_NavTag("NameTag2", index, HUD::HUD_OBJ_MISSION_GROUP_3, HUD::HUD_OBJ_IMAGE_4,
			HUD::HUD_OBJ_MARKER_3, HUD::HUD_OBJ_MARKER_7);
		m_tags[3] = new (0x10) HUDObject_NavTag("NameTag3", index, HUD::HUD_OBJ_MARKER_GROUP_4, HUD::HUD_OBJ_IMAGE_2,
			HUD::HUD_OBJ_MARKER_4, HUD::HUD_OBJ_MARKER_8);
	}

	HUDObject_NavTagGroup::~HUDObject_NavTagGroup()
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

	void HUDObject_NavTagGroup::Reset()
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
	}

	void HUDObject_NavTagGroup::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			if (m_tags[i] != 0)
			{
				m_tags[i]->Update(deltaTime);
			}
		}
	}

	void HUDObject_NavTagGroup::Hide(unsigned int immediate)
	{
		HUDObject::Hide(immediate);
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			m_tags[i]->Hide(1);
		}
	}

	void HUDObject_NavTagGroup::Show(unsigned int immediate)
	{
		HUDObject::Show(immediate);
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			m_tags[i]->Show(1);
		}
	}

	void HUDObject_NavTagGroup::Enable()
	{
		m_on = 1;
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			m_tags[i]->Enable();
		}
	}

	void HUDObject_NavTagGroup::Disable()
	{
		m_on = 0;
		Hide(1);
		for (unsigned int i = 0; i < kNumTags; ++i)
		{
			m_tags[i]->Disable();
		}
	}

	void HUDObject_NavTagGroup::SetParams(const HUD::NavTagParams* params, unsigned int count) const
	{
		if (m_on == 0)
		{
			return;
		}
		for (int i = 0; i < 4; ++i)
		{
			m_tags[i]->Hide(1);
		}
		if (params == 0 || count == 0)
		{
			return;
		}
		const HUD::NavTagParams* block = params;
		unsigned int used = 0;
		for (unsigned int i = 0; i < 4; ++i)
		{
			if (m_tags[i]->m_on != 0)
			{
				m_tags[i]->SetParams(*block);
				++used;
				++block;
			}
			if (count <= used)
			{
				return;
			}
		}
	}
}
