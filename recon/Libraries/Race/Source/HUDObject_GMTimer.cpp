// The game modes' countdown timer (HUD object row 0x178): a bar keyframed by the time (mode 0:
// the fraction of the current second, 1: the time over its maximum, 2: like 0 but empty in the
// last second), the whole seconds as text, the text's colour (the viewport colour, red below ten
// seconds, or an override set with SetRGB), a flash animation and a warning animation for the
// last five (mode 2: six) seconds. The first viewport's timer also tells the HUD manager once
// (message 0x78) that a timer is running.
//
// The table names g_HUDGMTimer* (per viewport scene object
// hashes), the member names and kObjectID_GMTimer are descriptive.
#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "World.h"
#include "HUDManager.h"
#include "HUDObject_GMTimer.h"
#include "HUDObjectNames.h"
#include <math.h>
#include <stdio.h>
#include "GenHashTable_HUDHashes.h"

// the HUD object colour of one viewport (0x0066FAB0, HUDInstance.cpp)
#include "SlCore/Common/SlColour.h"
#include "Libraries/Race/Source/HUDObject.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const unsigned int kStringSize = 0x40;

		const unsigned int kKeyframe_BarA = HUDHash_100;
		const unsigned int kKeyframe_BarB = HUDHash_0;
		const unsigned int kAnim_Play = 0xFC6DB270;
		const unsigned int kAnim_Loop = 0x6BE98721;
	}

	HUDObject_GMTimer::HUDObject_GMTimer(unsigned int index)
		: HUDObject("GMTimer", index, HUD::HUD_OBJ_TIMER_CENTRAL,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END),
		m_text(kStringSize), m_text2(kStringSize)
	{
		InternalReset();
	}

	HUDObject_GMTimer::~HUDObject_GMTimer()
	{
	}

	void HUDObject_GMTimer::InternalReset()
	{
		m_time = 0.0f;
		m_unknown34 = 0;
		m_unknown38 = 0;
		m_unknown40 = -1.0f;
		m_unknown3C = 0;
		m_messageSent = 0;
		m_flashTime = 0.0f;
		m_warningShown = 0;
		m_colour = 0;
		m_mode = HUD::TimerFormat_Fill;
		m_lastColour = 0;
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
		sprintf_s(m_text2.m_pBuffer, m_text2.m_uSize, "");
	}

	void HUDObject_GMTimer::Reset()
	{
		HUDObject::Reset();
		InternalReset();
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_CENTRAL].m_hashes[m_viewColumn];
		SceneManager* const keyScenes = ToolSceneManager();
		keyScenes->SetToKeyframe(object, kKeyframe_Reset, true);
	}

	void HUDObject_GMTimer::Update(float deltaTime)
	{
		char text[32];
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);
		float fraction = static_cast<float>(fmod(static_cast<double>(m_time), 1.0));
		const float whole = m_time - fraction;
		switch (m_mode)
		{
		case HUD::TimerFormat_Ceil:
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL].m_hashes[m_viewColumn];
			ToolSceneManager()->SetObjectKeyframeByHash(object, kKeyframe_BarA, kKeyframe_BarB, fraction, true);
			sprintf_s(text, sizeof(text), "%.0f", static_cast<double>(whole) + 1.0);
			break;
		}
		case HUD::TimerFormat_Fill:
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL].m_hashes[m_viewColumn];
			const float bar = m_time / m_maxTime;
			ToolSceneManager()->SetObjectKeyframeByHash(object, kKeyframe_BarA, kKeyframe_BarB, bar, true);
			sprintf_s(text, sizeof(text), "%.0f", static_cast<double>(whole) + 0.0);
			break;
		}
		case HUD::TimerFormat_Floor:
		{
			if (whole < 1.0f)
			{
				fraction = 0.0f;
			}
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL].m_hashes[m_viewColumn];
			ToolSceneManager()->SetObjectKeyframeByHash(object, kKeyframe_BarA, kKeyframe_BarB, fraction, true);
			sprintf_s(text, sizeof(text), "%.0f", static_cast<double>(whole));
			break;
		}
		}
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, text);
		const unsigned int textObject = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(textObject, &m_text);

		if (m_colour != 0)
		{
			if (m_colour != m_lastColour)
			{
				m_lastColour = m_colour;
				HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_ANIM_GROUP, SlColour<0, 1, 2, 3>(kColour_White));
				HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_OUTER_CENTRAL, SlColour<0, 1, 2, 3>(m_colour));
				HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_CENTRAL, SlColour<0, 1, 2, 3>(m_colour));
				HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIMER_COUNT_CENTRAL, SlColour<0, 1, 2, 3>(m_colour));
			}
		}
		else
		{
			SlColour<0, 1, 2, 3> colour = GetViewportColour();
			if (whole < 10.0f)
			{
				colour = SlColour<0, 1, 2, 3>(0xFE, 0x59, 0x00, 0xFF);
			}
			HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_ANIM_GROUP, SlColour<0, 1, 2, 3>(0xFF, 0xFF, 0xFF, 0xFF));
			HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_CENTRAL, colour);
			HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_OUTER_CENTRAL, colour);
			HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIMER_COUNT_CENTRAL, colour);
		}

		if (m_flashTime > 0.0f)
		{
			const float left = m_flashTime - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			m_flashTime = left;
			if (left <= 0.0f)
			{
				const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_OUTER_CENTRAL].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, kAnim_Play, kAnim_Play, PLAYBACK_LINEAR, true);
			}
		}

		const float warningTime = m_mode == HUD::TimerFormat_Floor ? 6.0f : 5.0f;
		if (warningTime > whole)
		{
			if (m_warningShown == 0)
			{
				const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL_2].m_hashes[m_viewColumn];
				SceneManager* const playScenes = ToolSceneManager();
				playScenes->PlayObjectAnimByHash(object, kAnim_Play, kAnim_Play, kAnim_Loop, PLAYBACK_LINEAR, -1, true);
			}
			m_warningShown = 1;
		}
		else
		{
			if (m_warningShown != 0)
			{
				const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL_2].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(object, kAnim_Play, kAnim_Play, PLAYBACK_LINEAR, true);
			}
			m_warningShown = 0;
		}

		if (m_viewColumn == 0 && m_messageSent == 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager
				->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_START, 0, 0, 0);
			m_messageSent = 1;
		}
	}

	void HUDObject_GMTimer::ShowText(unsigned int show)
	{
		if (show != 0)
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL_2].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, true);
			return;
		}
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL_2].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(object, true);
	}

	void HUDObject_GMTimer::SetBarSize(float time, float maximum, unsigned int showFrame, unsigned int mode)
	{
		if (m_on == 0)
		{
			return;
		}
		if (showFrame == 0)
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_BOMB_ICON].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(object, true);
		}
		m_mode = mode & ~HUD::TimerFormat_HideOver30;
		if ((mode & HUD::TimerFormat_HideOver30) == 0 || !(m_time > 30.0f))
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, true);
		}
		else
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT_CENTRAL].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(object, true);
		}
		m_time = time;
		if (time < 0.0f)
		{
			m_time = 0.0f;
		}
		m_maxTime = maximum;
	}

	void HUDObject_GMTimer::SetRGB(unsigned int colour)
	{
		m_colour = colour;
	}

	void HUDObject_GMTimer::FlashTimer()
	{
		m_flashTime = 3.0f;
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_OUTER_CENTRAL].m_hashes[m_viewColumn];
		SceneManager* const playScenes2 = ToolSceneManager();
		playScenes2->PlayObjectAnimByHash(object, kAnim_Play, kAnim_Play, kAnim_Loop, PLAYBACK_LINEAR, -1, true);
	}
}
