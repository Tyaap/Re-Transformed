// The game modes' health bar (HUD object row 0x161): either a bar keyframed by a size (SetBarSize,
// the count text hidden) or a count shown as text (SetBarCount, the size bar hidden) that pulses
// when it changes, an optional text, a pursuit icon and a colour override for all its parts. The
// player and badnik health meters (rows 0x167 / 0x16B) are simpler bars that pulse and play a
// sound when their size changes and flash red while it is below 5%.
//
// The table names g_HUDGMHealthBar* / g_HUDGMPlayerHealth* /
// g_HUDGMBadnickHealth* (per viewport scene object hashes) and the member names are descriptive.
#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "CSizedStringGen.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "World.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_GMBadnickHealth.h"
#include "HUDObject_GMHealthBar.h"
#include "HUDObject_GMPlayerHealth.h"
#include "HUDObjectNames.h"
#include "SlCore/Common/SlColour.h"
#include "SlCore/Common/SlStringT.h"
#include <math.h>
#include <stdio.h>
#include "Libraries/Race/Source/HUDObject.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const unsigned int kStringSize = 0x40;
		const int kNoCount = static_cast<int>(0xAC1DFADE);

		const unsigned int kKeyframe_A = HUDHash_100;
		const unsigned int kKeyframe_B = HUDHash_0;
		const unsigned int kKeyframe_C = HUDHash_1;
		const unsigned int kAnim_PulseA = 0xE1CD2D82;
		const unsigned int kAnim_PulseB = 0x089379F7;
		const unsigned int kColour_Flash = 0x010000FF;
		const float kFlashTime = 0.15f;
	}

	void HUDObject_GMHealthBar::InternalReset()
	{
		m_barSize = 0.0f;
		m_lastBarSize = 0.0f;
		m_unknown3C = 0;
		m_lastValue = -1.0f;
		m_barCount = 0;
		m_lastBarCount = kNoCount;
		m_unknown40 = 0;
		m_sizeMode = 1;
		m_colour = 0;
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
	}

	HUDObject_GMHealthBar::HUDObject_GMHealthBar(unsigned int index)
		: HUDObject("GMHealthBar", index, HUD::HUD_OBJ_TIMER_MAIN,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END),
		m_text(kStringSize)
	{
		InternalReset();
	}

	HUDObject_GMHealthBar::~HUDObject_GMHealthBar()
	{
	}

	void HUDObject_GMHealthBar::Reset()
	{
		HUDObject::Reset();
		InternalReset();
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_MAIN].m_hashes[m_viewColumn];
		SceneManager* const keyScenes = ToolSceneManager();
		keyScenes->SetToKeyframe(object, kKeyframe_Reset, true);
	}

	void HUDObject_GMHealthBar::Update(float deltaTime)
	{
		char text[32];
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);
		if (m_sizeMode == 0)
		{
			const unsigned int bar = g_HUDObjectNames[HUD::HUD_OBJ_TIMER].m_hashes[m_viewColumn];
			ToolSceneManager()->SetObjectKeyframeByHash(bar, kKeyframe_A, kKeyframe_B, 0.0f, true);
			sprintf_s(text, sizeof(text), "%d", m_barCount);
			sprintf_s(m_text.m_pBuffer, m_text.m_uSize, text);
			const unsigned int count = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT].m_hashes[m_viewColumn];
			ToolSceneManager()->ChangeTextObjectString(count, &m_text);
			if (m_barCount != m_lastBarCount)
			{
				if (m_lastBarCount != kNoCount)
				{
					const unsigned int timerMain = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_MAIN].m_hashes[m_viewColumn];
					ToolSceneManager()->PlayObjectAnimByHash(timerMain, kAnim_PulseA, kAnim_PulseB, PLAYBACK_LINEAR, false);
				}
				m_lastBarCount = m_barCount;
			}
		}
		else
		{
			const float size = m_barSize;
			const unsigned int bar = g_HUDObjectNames[HUD::HUD_OBJ_TIMER].m_hashes[m_viewColumn];
			ToolSceneManager()->SetObjectKeyframeByHash(bar, kKeyframe_A, kKeyframe_B, size, true);
			if (m_lastBarSize != m_barSize)
			{
				m_lastBarSize = m_barSize;
				const unsigned int timerMain = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_MAIN].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(timerMain, kAnim_PulseA, kAnim_PulseB, PLAYBACK_LINEAR, false);
			}
		}
	}

	void HUDObject_GMHealthBar::SetBarSize(float size)
	{
		if (m_on != 0)
		{
			const unsigned int count = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_COUNT].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(count, true);
			m_barSize = size;
			m_sizeMode = 1;
		}
	}

	void HUDObject_GMHealthBar::SetBarCount(unsigned int count)
	{
		if (m_on != 0)
		{
			const unsigned int segments = g_HUDObjectNames[HUD::HUD_OBJ_ICON_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(segments, true);
			m_sizeMode = 0;
			m_barCount = static_cast<int>(count);
		}
	}

	void HUDObject_GMHealthBar::ShowPursuitIcon(unsigned int show)
	{
		const unsigned int iconObject = g_HUDObjectNames[HUD::HUD_OBJ_ICON_GROUP_2].m_hashes[m_viewColumn];
		if (show != 0)
		{
			ToolSceneManager()->ShowObject(iconObject, true);
		}
		else
		{
			ToolSceneManager()->HideObject(iconObject, true);
		}
	}

	void HUDObject_GMHealthBar::SetText(unsigned int text)
	{
		if (text == 0)
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TEXT].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(object, true);
			return;
		}
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_TEXT].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(object, text);
	}

	void HUDObject_GMHealthBar::ShowText(unsigned int show)
	{
		const unsigned int textObject = g_HUDObjectNames[HUD::HUD_OBJ_TEXT].m_hashes[m_viewColumn];
		if (show != 0)
		{
			ToolSceneManager()->ShowObject(textObject, true);
		}
		else
		{
			ToolSceneManager()->HideObject(textObject, true);
		}
	}

	// the colour of every part of the bar (the pulse object stays white)
	void HUDObject_GMHealthBar::SetRGB(unsigned int colour)
	{
		m_colour = colour;
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIMER, SlColour<0, 1, 2, 3>(colour));
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIMER_COUNT, SlColour<0, 1, 2, 3>(m_colour));
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TIMER_MAIN, SlColour<0, 1, 2, 3>(kColour_White));
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_TEXT, SlColour<0, 1, 2, 3>(m_colour));
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_ICON_GROUP, SlColour<0, 1, 2, 3>(m_colour));
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_ICON_GROUP_2, SlColour<0, 1, 2, 3>(m_colour));
	}

	void HUDObject_GMHealthBar::SetCentered()
	{
		const unsigned int enemyHealth = g_HUDObjectNames[HUD::HUD_OBJ_ENEMY_HEALTH].m_hashes[m_viewColumn];
		ToolSceneManager()->PlayObjectAnimByHash(enemyHealth, HUDHash_KEYFRAME_1, HUDHash_KEYFRAME_1, PLAYBACK_LINEAR, false);
	}

	HUDObject_GMPlayerHealth::HUDObject_GMPlayerHealth(unsigned int index)
		: HUDObject("GMPlayerHealth", index, HUD::HUD_OBJ_PLAYER_LIFE_BAR,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
		m_barSize = 1.0f;
		m_lastBarSize = 1.0f;
		m_flashTime = 0.0f;
		m_time = 0.0f;
	}

	void HUDObject_GMPlayerHealth::Reset()
	{
		HUDObject::Reset();
		m_barSize = 1.0f;
		m_lastBarSize = 1.0f;
		m_flashTime = 0.0f;
		m_time = 0.0f;
	}

	void HUDObject_GMPlayerHealth::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		m_time = deltaTime + m_time;
		HUDObject::Update(deltaTime);
		if (m_lastBarSize != m_barSize)
		{
			m_lastBarSize = m_barSize;
			const unsigned int anim = g_HUDObjectNames[HUD::HUD_OBJ_PLAYER_LIFE_BAR].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(anim, kAnim_PulseA, kAnim_PulseB, PLAYBACK_LINEAR, false);
			m_flashTime = kFlashTime;
			SlStringT<char> sound("Play_Timer_Count_final");
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
		}
		SlColour<0, 1, 2, 3> colour = GetViewportColour();
		if (m_flashTime > 0.0f)
		{
			colour = SlColour<0, 1, 2, 3>(kColour_Flash);
			m_flashTime = m_flashTime - deltaTime;
		}
		else if (m_barSize < 0.05f)
		{
			const float blink = static_cast<float>(fmod(static_cast<double>(m_time), static_cast<double>(0.2f)));
			if (blink < 0.1f)
			{
				colour = SlColour<0, 1, 2, 3>(kColour_Flash);
			}
		}
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_PLAYER_LIFE_BAR_METER, colour);
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_PLAYER_LIFE_BAR_OUTER, colour);
		const float size = m_barSize;
		const unsigned int bar = g_HUDObjectNames[HUD::HUD_OBJ_PLAYER_LIFE_BAR_METER].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectKeyframeByHash(bar, kKeyframe_C, kKeyframe_A, size, true);
	}

	void HUDObject_GMPlayerHealth::SetBarSize(float size)
	{
		if (m_on != 0)
		{
			m_barSize = size;
		}
	}

	void HUDObject_GMPlayerHealth::SetIcon(unsigned int texture)
	{
		const unsigned int icon = g_HUDObjectNames[HUD::HUD_OBJ_PLAYER_LIFE_BAR_ICON].m_hashes[m_viewColumn];
		ToolSceneManager()->SetNewTexture(icon, texture);
	}

	HUDObject_GMBadnickHealth::HUDObject_GMBadnickHealth(unsigned int index)
		: HUDObject("GMBadnickHealth", index, HUD::HUD_OBJ_ENEMY_HEALTH_02,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
		m_barSize = 1.0f;
		m_lastBarSize = 1.0f;
		m_flashTime = 0.0f;
		m_time = 0.0f;
	}

	// folded with HUDObject_GMPlayerHealth::Reset (0x007185F0)
	void HUDObject_GMBadnickHealth::Reset()
	{
		HUDObject::Reset();
		m_barSize = 1.0f;
		m_lastBarSize = 1.0f;
		m_flashTime = 0.0f;
		m_time = 0.0f;
	}

	void HUDObject_GMBadnickHealth::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		m_time = deltaTime + m_time;
		HUDObject::Update(deltaTime);
		if (m_lastBarSize != m_barSize)
		{
			m_lastBarSize = m_barSize;
			const unsigned int anim = g_HUDObjectNames[HUD::HUD_OBJ_ENEMY_HEALTH_02].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(anim, kAnim_PulseA, kAnim_PulseB, PLAYBACK_LINEAR, false);
			m_flashTime = kFlashTime;
			SlStringT<char> sound("Play_Timer_Count_final");
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(sound, 0, 0);
		}
		SlColour<0, 1, 2, 3> colour = GetViewportColour();
		if (m_flashTime > 0.0f)
		{
			colour = SlColour<0, 1, 2, 3>(kColour_Flash);
			m_flashTime = m_flashTime - deltaTime;
		}
		else if (m_barSize < 0.05f)
		{
			const float blink = static_cast<float>(fmod(static_cast<double>(m_time), static_cast<double>(0.2f)));
			if (blink < 0.1f)
			{
				colour = SlColour<0, 1, 2, 3>(kColour_Flash);
			}
		}
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_ENEMY_LIFE_BAR_METER_02, colour);
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_ENEMY_LIFE_BAR_OUTER_02, colour);
		const float size = m_barSize;
		const unsigned int bar = g_HUDObjectNames[HUD::HUD_OBJ_TIMER_02].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectKeyframeByHash(bar, kKeyframe_A, kKeyframe_C, size, true);
	}

	void HUDObject_GMBadnickHealth::SetIcon(unsigned int texture)
	{
		const unsigned int icon = g_HUDObjectNames[HUD::HUD_OBJ_ICON_02].m_hashes[m_viewColumn];
		ToolSceneManager()->SetNewTexture(icon, texture);
	}

	void HUDObject_GMBadnickHealth::SetRgb(unsigned int colour)
	{
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_ENEMY_LIFE_BAR_METER_02, SlColour<0, 1, 2, 3>(colour));
		HUD_SetObjectColour(m_viewColumn, HUD::HUD_OBJ_ENEMY_LIFE_BAR_OUTER_02, SlColour<0, 1, 2, 3>(colour));
	}
}
