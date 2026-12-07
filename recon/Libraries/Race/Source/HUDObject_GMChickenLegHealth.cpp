#include "CSizedStringGen.h"
#include "HUDObject_GMChickenLegHealth.h"
#include "HUDObjectNames.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <stdio.h>
#include "GenHashTable_HUDHashes.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "CSizedStringGen.inl"

namespace HUD
{
	namespace
	{
		const unsigned int kStringSize = 0x40;
	}

	HUDObject_GMChickenLegHealth::HUDObject_GMChickenLegHealth(unsigned int index)
		: HUDObject("GMChickenLegHealth", index, HUD::HUD_OBJ_TIMER_CENTRAL_GOLDEN_AXE,
			HUDHash_ANIM_ON_START,
			HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END),
		m_text(kStringSize)
	{
		m_level = 0.0f;
		m_displayValue = 0.0f;
		m_targetValue = 0.0f;
		m_lastValue = -1.0f;
		m_count = 0;
		m_unknown30 = 0;
		m_unknown40 = 0;
		m_showBar = 1;

		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
	}

// SetValue: the bar's object (HUD object row 0x173) hides while the new value animates in
//.
	void HUDObject_GMChickenLegHealth::SetValue(float value)
	{
		if (m_on == 0)
		{
			return;
		}
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL_LEFT].m_hashes[static_cast<unsigned int>(m_viewColumn)];
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(object, true);
		m_level = value;
		m_showBar = 1;
	}

	void HUDObject_GMChickenLegHealth::Update(float dt)
	{
		if (m_on == 0)
		{
			return;
		}
		HUD::HUDObject::Update(dt);
		if (m_showBar != 0)
		{
			const float level = m_level;
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetObjectKeyframeByHash(g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_GOLDEN_AXE_LEFT].m_hashes[m_viewColumn], HUDHash_100, HUDHash_0, level, true);
			return;
		}
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetObjectKeyframeByHash(g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_GOLDEN_AXE_LEFT].m_hashes[m_viewColumn], HUDHash_100, HUDHash_0, 0.0f, true);
		char count[0x20];
		sprintf_s(count, 0x20, "%d", m_count);
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, count);
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL_LEFT].m_hashes[static_cast<unsigned int>(m_viewColumn)], &m_text);
	}

	HUDObject_GMChickenLegHealth::~HUDObject_GMChickenLegHealth()
	{
	}

// Reset (shared with HUDObject_GMChickenLegBoost): the HUD object resets, the state words clear (to -1 and 1) and the text empties.
	void HUDObject_GMChickenLegHealth::Reset()
	{
		HUD::HUDObject::Reset();
		char* const buffer = m_text.m_pBuffer;
		m_level = 0.0f;
		m_displayValue = 0.0f;
		m_count = 0;
		m_targetValue = 0.0f;
		m_unknown30 = 0;
		m_unknown40 = 0;
		m_lastValue = -1.0f;
		const unsigned int size = m_text.m_uSize;
		m_showBar = 1;
		sprintf_s(buffer, size, "");
	}
}
