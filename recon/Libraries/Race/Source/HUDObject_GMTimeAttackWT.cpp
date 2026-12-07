// The world tour time attack HUD. Update counts the message timer down, then plays the
// message's out animation (and hides the extra object when the timer was already 0).
// SetIcons sets the textures of the medal and the target icons, hides three pieces, and
// stores the target icon.
//
// The g_HUDTimeAttackWT* tables (per view object hashes) and
// the texture hash are descriptive.
#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "CSizedStringGen.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/HUDObject_GMTimeAttack.h"
#include "HUDObject_GMTimeAttackWT.h"
#include "HUDObjectNames.h"
#include "SlCore/Common/SlColour.h"
#include "TextHashes.h"
#include <math.h>
#include <stdio.h>

#include "GenHashTable_HUDHashes.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"

namespace HUD
{
	namespace
	{
		const unsigned int kTexture_Blank = 0xA7BB42A2;
	}

	namespace
	{
		const unsigned int kWT_TextSize = 0x20;
	}

	HUDObject_GMTimeAttackWT::HUDObject_GMTimeAttackWT(unsigned int index)
		: HUDObject("GMTimeAttackWT", index, HUD::HUD_OBJ_TIME_ATTACK_WT,
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_START), static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_END),
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
		m_text0 = new CSizedStringGen(kWT_TextSize);
		m_time = new CSizedStringGen(kWT_TextSize);
		m_target = new CSizedStringGen(kWT_TextSize);
		m_delta = new CSizedStringGen(kWT_TextSize);
		m_text4 = new CSizedStringGen(kWT_TextSize);
		m_messageTimer = 0.0f;
		reinterpret_cast<HUD::HUDObject_GMTimeAttack*>(this)->ClearText();
	}

	HUDObject_GMTimeAttackWT::~HUDObject_GMTimeAttackWT()
	{
		delete m_text0;
		delete m_time;
		delete m_target;
		delete m_delta;
		delete m_text4;
	}

	// the race time and the target time; the target is shown in red, or in the viewport colour once
	// the time has gone past it
	void HUDObject_GMTimeAttackWT::SetTimes(float, float time, float, float target)
	{
		unsigned int minutes;
		unsigned int seconds;
		unsigned int milliseconds;
		TimeToMinSecMillis(time, &minutes, &seconds, &milliseconds);
		sprintf_s(m_time->m_pBuffer, m_time->m_uSize, "%02u:%02u:%03u", minutes, seconds, milliseconds);
		const unsigned int timeObject = g_HUDObjectNames[HUD::HUD_OBJ_GHOST_TIME_WT].m_hashes[m_viewColumn];
		CSizedStringGen* const timeText = m_time;
		ToolSceneManager()->ChangeTextObjectString(timeObject, timeText);
		TimeToMinSecMillis(target, &minutes, &seconds, &milliseconds);
		sprintf_s(m_target->m_pBuffer, m_target->m_uSize, "%02u:%02u:%03u", minutes, seconds, milliseconds);
		const unsigned int targetObject = g_HUDObjectNames[HUD::HUD_OBJ_TIME_CENTRAL_TOTAL_WT].m_hashes[m_viewColumn];
		CSizedStringGen* const targetText = m_target;
		ToolSceneManager()->ChangeTextObjectString(targetObject, targetText);
		unsigned int colour = SlColourStatic<SlColourRGBA>::RED.m_packed;
		if (target < time)
		{
			colour = GetViewportColour().m_packed;
		}
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIME_CENTRAL_TOTAL_WT, SlColour<0, 1, 2, 3>(colour));
	}

	// the difference to the target (plus in red, minus in green) and the medal message: 1 and 2 show
	// the message for the first or second medal with its icon, -1 shows no message
	void HUDObject_GMTimeAttackWT::SetText(float time, float best, int medal)
	{
		if (best > 0.0f)
		{
			const unsigned int popOut = g_HUDObjectNames[HUD::HUD_OBJ_POP_OUT].m_hashes[m_viewColumn];
			SceneManager* const showScenes = ToolSceneManager();
			showScenes->ShowObject(popOut, true);
			const unsigned int popOut2 = g_HUDObjectNames[HUD::HUD_OBJ_POP_OUT].m_hashes[m_viewColumn];
			SceneManager* const playScenes = ToolSceneManager();
			playScenes->PlayObjectAnimByHash(popOut2, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
			char sign = 0x2B;
			unsigned int colour = SlColourStatic<SlColourRGBA>::RED.m_packed;
			const float delta = fabsf(time - best);
			if (time < best)
			{
				sign = 0x2D;
				colour = SlColourStatic<SlColourRGBA>::GREEN.m_packed;
			}
			unsigned int minutes;
			unsigned int seconds;
			unsigned int milliseconds;
			TimeToMinSecMillis(delta, &minutes, &seconds, &milliseconds);
			sprintf_s(m_delta->m_pBuffer, m_delta->m_uSize, "%c%02u:%02u:%03u", static_cast<int>(sign), minutes, seconds, milliseconds);
			const unsigned int deltaObject = g_HUDObjectNames[HUD::HUD_OBJ_TIME_CENTRAL_LAP_WT].m_hashes[m_viewColumn];
			CSizedStringGen* const deltaText = m_delta;
			ToolSceneManager()->ChangeTextObjectString(deltaObject, deltaText);
			HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIME_CENTRAL_LAP_WT, SlColour<0, 1, 2, 3>(colour));
		}
		if (medal == 1)
		{
			const unsigned int timeAttackMessageTextWt = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_MESSAGE_TEXT_WT].m_hashes[m_viewColumn];
			SceneManager* const textScenes = ToolSceneManager();
			textScenes->ChangeTextObjectString(timeAttackMessageTextWt, HASH_LAP_2);
			const unsigned int strike1 = g_HUDObjectNames[HUD::HUD_OBJ_STRIKE_1].m_hashes[m_viewColumn];
			SceneManager* const showScenes2 = ToolSceneManager();
			showScenes2->ShowObject(strike1, true);
			const unsigned int icon = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_WT_HEAD_2].m_hashes[m_viewColumn];
			const unsigned int texture = m_targetIcon;
			SceneManager* const textureScenes = ToolSceneManager();
			textureScenes->SetNewTexture(icon, texture);
		}
		else if (medal == 2)
		{
			const unsigned int timeAttackMessageTextWt = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_MESSAGE_TEXT_WT].m_hashes[m_viewColumn];
			SceneManager* const textScenes2 = ToolSceneManager();
			textScenes2->ChangeTextObjectString(timeAttackMessageTextWt, HASH_LAP_FINAL);
			const unsigned int strike2 = g_HUDObjectNames[HUD::HUD_OBJ_STRIKE_2].m_hashes[m_viewColumn];
			SceneManager* const showScenes3 = ToolSceneManager();
			showScenes3->ShowObject(strike2, true);
			const unsigned int icon = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_WT_HEAD_3].m_hashes[m_viewColumn];
			const unsigned int texture = m_targetIcon;
			SceneManager* const textureScenes2 = ToolSceneManager();
			textureScenes2->SetNewTexture(icon, texture);
		}
		else if (medal == -1)
		{
			m_messageTimer = 3.0f;
			return;
		}
		const unsigned int timeAttackMessageTextWt = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_MESSAGE_TEXT_WT].m_hashes[m_viewColumn];
		SceneManager* const showScenes4 = ToolSceneManager();
		showScenes4->ShowObject(timeAttackMessageTextWt, true);
		m_messageTimer = 3.0f;
	}

	void HUDObject_GMTimeAttackWT::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}

		HUDObject::Update(deltaTime);

		if (m_messageTimer > 0.0f)
		{
			m_messageTimer = m_messageTimer - deltaTime;
			if (m_messageTimer <= 0.0f)
			{
				const unsigned int popOut = g_HUDObjectNames[HUD::HUD_OBJ_POP_OUT].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(popOut, HUDHash_ANIM_ON_END, HUDHash_KEYFRAME_0, PLAYBACK_LINEAR, true);
			}
		}
		else
		{
			const unsigned int timeAttackMessageTextWt = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_MESSAGE_TEXT_WT].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(timeAttackMessageTextWt, true);
		}
	}

	void HUDObject_GMTimeAttackWT::SetIcons(unsigned int target, unsigned int medal)
	{
		const unsigned int ghostIconWt = g_HUDObjectNames[HUD::HUD_OBJ_GHOST_ICON_WT].m_hashes[m_viewColumn];
		ToolSceneManager()->SetNewTexture(ghostIconWt, medal);
		const unsigned int timeCentralLapWtHead = g_HUDObjectNames[HUD::HUD_OBJ_TIME_CENTRAL_LAP_WT_HEAD].m_hashes[m_viewColumn];
		ToolSceneManager()->SetNewTexture(timeCentralLapWtHead, medal);
		const unsigned int strike1 = g_HUDObjectNames[HUD::HUD_OBJ_STRIKE_1].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(strike1, true);
		const unsigned int strike2 = g_HUDObjectNames[HUD::HUD_OBJ_STRIKE_2].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(strike2, true);
		const unsigned int strike3 = g_HUDObjectNames[HUD::HUD_OBJ_STRIKE_3].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(strike3, true);

		m_targetIcon = target;

		const unsigned int timeAttackWtHead1 = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_WT_HEAD_1].m_hashes[m_viewColumn];
		ToolSceneManager()->SetNewTexture(timeAttackWtHead1, target);
		const unsigned int timeAttackWtHead2 = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_WT_HEAD_2].m_hashes[m_viewColumn];
		ToolSceneManager()->SetNewTexture(timeAttackWtHead2, kTexture_Blank);
		const unsigned int timeAttackWtHead3 = g_HUDObjectNames[HUD::HUD_OBJ_TIME_ATTACK_WT_HEAD_3].m_hashes[m_viewColumn];
		ToolSceneManager()->SetNewTexture(timeAttackWtHead3, kTexture_Blank);
	}

	// 0x007146E0 folded into HUD::HUDObject_GMTimeAttack::ClearText on PC (identical code)
	void HUDObject_GMTimeAttackWT::ClearText()
	{
		sprintf_s(m_text0->m_pBuffer, m_text0->m_uSize, "");
		sprintf_s(m_time->m_pBuffer, m_time->m_uSize, "");
		sprintf_s(m_target->m_pBuffer, m_target->m_uSize, "");
		sprintf_s(m_delta->m_pBuffer, m_delta->m_uSize, "");
		sprintf_s(m_text4->m_pBuffer, m_text4->m_uSize, "");
	}

	// 0x00714750 folded into HUD::HUDObject_GMTimeAttack::Reset on PC (identical code): hides the
	// object and empties the texts
	void HUDObject_GMTimeAttackWT::Reset()
	{
		Hide(1);
		ClearText();
	}
}
