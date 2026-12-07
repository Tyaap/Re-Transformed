// The time attack game mode's HUD. TimeToMinSecMillis splits a time in seconds into minutes,
// seconds (0..59) and milliseconds (0..999). Update counts the "split" message's display timer
// down and hides the two message objects when it has run out.
//
// g_HUDTimeAttack* are per view object tables.
#include "Libraries/Race/Source/HUDObject_GMTimeAttack.h"
#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "CSizedStringGen.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDObjectNames.h"
#include <math.h>
#include <stdio.h>

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
void TimeToMinSecMillis(float time, unsigned int* minutes, unsigned int* seconds, unsigned int* milliseconds)
{
	*minutes = static_cast<unsigned int>(time / 60.0);
	*seconds = static_cast<unsigned int>(time) % 60;
	*milliseconds = static_cast<unsigned int>(time * 1000.0) % 1000;
}

namespace HUD
{
	namespace
	{
		const unsigned int kTextSize = 0x20;
	}

	HUDObject_GMTimeAttack::HUDObject_GMTimeAttack(unsigned int index)
		: HUDObject("GMTimeAttack", index, HUD::HUD_OBJ_TIME_ATTACK,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
		m_time = new CSizedStringGen(kTextSize);
		m_text1 = new CSizedStringGen(kTextSize);
		m_target = new CSizedStringGen(kTextSize);
		m_delta = new CSizedStringGen(kTextSize);
		m_text4 = new CSizedStringGen(kTextSize);
		m_splitTimer = 0.0f;
		ClearText();
	}

	HUDObject_GMTimeAttack::~HUDObject_GMTimeAttack()
	{
		delete m_time;
		delete m_text1;
		delete m_target;
		delete m_delta;
		delete m_text4;
	}

	void HUDObject_GMTimeAttack::ClearText()
	{
		sprintf_s(m_time->m_pBuffer, m_time->m_uSize, "");
		sprintf_s(m_text1->m_pBuffer, m_text1->m_uSize, "");
		sprintf_s(m_target->m_pBuffer, m_target->m_uSize, "");
		sprintf_s(m_delta->m_pBuffer, m_delta->m_uSize, "");
		sprintf_s(m_text4->m_pBuffer, m_text4->m_uSize, "");
	}

	// hides the object and empties the texts
	void HUDObject_GMTimeAttack::Reset()
	{
		Hide(1);
		ClearText();
	}

	// the current time (white, red while it is under the target) and the target time
	void HUDObject_GMTimeAttack::SetTimes(float time, float, float, float target)
	{
		unsigned int minutes;
		unsigned int seconds;
		unsigned int milliseconds;
		if (time < 0.0f)
		{
			time = 0.0f;
		}
		TimeToMinSecMillis(time, &minutes, &seconds, &milliseconds);
		sprintf_s(m_time->m_pBuffer, m_time->m_uSize, "%02u:%02u:%03u", minutes, seconds, milliseconds);
		const unsigned int timeObject = g_HUDObjectNames[HUD::HUD_OBJ_PERSONAL_BEST_TIME].m_hashes[m_viewColumn];
		CSizedStringGen* const timeText = m_time;
		ToolSceneManager()->ChangeTextObjectString(timeObject, timeText);
		unsigned int colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
		if (time < target && time > 0.0f)
		{
			colour = SlColourStatic<SlColourRGBA>::RED.m_packed;
		}
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIME_CENTRAL_TOTAL, SlColour<0, 1, 2, 3>(colour));
		TimeToMinSecMillis(target, &minutes, &seconds, &milliseconds);
		sprintf_s(m_target->m_pBuffer, m_target->m_uSize, "%02u:%02u:%03u", minutes, seconds, milliseconds);
		const unsigned int targetObject = g_HUDObjectNames[HUD::HUD_OBJ_TIME_CENTRAL_TOTAL].m_hashes[m_viewColumn];
		CSizedStringGen* const targetText = m_target;
		ToolSceneManager()->ChangeTextObjectString(targetObject, targetText);
	}

	// a split: the difference to the best time (a plus sign in red when slower, a minus sign in green
	// when faster) shown for three seconds, and the split message
	void HUDObject_GMTimeAttack::SetText(float time, float best, int split)
	{
		m_splitTimer = 3.0f;
		if (best > 0.0f || split == -1)
		{
			const unsigned int timeCentralLap = g_HUDObjectNames[HUD::HUD_OBJ_TIME_CENTRAL_LAP].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(timeCentralLap, true);
			char sign = 0x2B;
			float difference = fabsf(time - best);
			unsigned int colour = SlColourStatic<SlColourRGBA>::RED.m_packed;
			if (time < best)
			{
				sign = 0x2D;
				colour = SlColourStatic<SlColourRGBA>::LIMEGREEN.m_packed;
			}
			unsigned int minutes;
			unsigned int seconds;
			unsigned int milliseconds;
			TimeToMinSecMillis(difference, &minutes, &seconds, &milliseconds);
			sprintf_s(m_delta->m_pBuffer, m_delta->m_uSize, "%c%02u:%02u:%03u ", static_cast<int>(sign), minutes, seconds, milliseconds);
			const unsigned int deltaObject = g_HUDObjectNames[HUD::HUD_OBJ_TIME_CENTRAL_LAP].m_hashes[m_viewColumn];
			CSizedStringGen* const deltaText = m_delta;
			ToolSceneManager()->ChangeTextObjectString(deltaObject, deltaText);
			HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIME_CENTRAL_LAP, SlColour<0, 1, 2, 3>(colour));
			if (split == -1)
			{
				return;
			}
		}
		if (time < best || best <= 0.0f)
		{
			const unsigned int timeAttackMessageText = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_MESSAGE_TEXT].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(timeAttackMessageText, true);
		}
	}

	void HUDObject_GMTimeAttack::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}

		HUDObject::Update(deltaTime);

		if (m_splitTimer > 0.0f)
		{
			m_splitTimer = m_splitTimer - deltaTime;
			return;
		}

		const unsigned int messageObject = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_MESSAGE_TEXT].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(messageObject, true);
		const unsigned int lapObject = g_HUDObjectNames[HUD::HUD_OBJ_TIME_CENTRAL_LAP].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(lapObject, true);
	}
}