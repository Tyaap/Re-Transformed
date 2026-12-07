#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "ToolSceneManager.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeRender/Common/SeWindow.h"
#include "World.h"
#include "HUDObject_NameTag.h"

#include "NavTagParams.h"
#include "HUDObjectNames.h"
#include <stdio.h>
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "HUDObject_GMBattle.h"
#include "SlCore/Common/SlColour.h"
#include "SeCore/Common/SePtr.h"
#include "HUDSetup.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "PartyManager.h"
#include "CSizedStringGen.inl"
#include "SlMemory/Common/SlMemory.h"
#include <math.h>
#include "Libraries/Race/Source/RacingGame/RacerMarkerService.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_NameTag_FrameOffsetY = 47.0f;                                 // 0x00BA2690  (47)
float g_NameTag_IconCharWidth = 37.0f;                                // 0x00BA2694  (37)
float g_NameTag_FrameOffsetX = 37.0f;                                 // 0x00BA2698  (37)
float g_NameTag_ScreenScaleX = 0.00078125f;                           // 0x00BA269C  (1 / 1280)
float g_NameTag_ScreenScaleY = 0.0013888889f;                         // 0x00BA26A0  (1 / 720)
float g_NameTag_IconSpinTime = 1.5f;                                  // 0x00BA26A4  (1.5)
unsigned int g_NameTag_IconSpins = 4;                                 // 0x00BA26A8  (4)
float g_NameTag_ColourDefault = 0.05f;                                // 0x00BA26AC  (0.05)
int g_NameTag_LifeBlinkCount = 15;                                    // 0x00BA26B0
float g_NameTag_FadeTime = 0.2f;                                      // 0x00BA26B4  (0.2)
float g_NameTag_SizeLarge = 80.0f;                                    // 0x00BA26B8  (80)
float g_NameTag_SizeSmall = 65.0f;                                    // 0x00BA26BC  (65)
float g_NameTag_IconSize = 30.0f;            // 0x00BA26C0  (30)
float g_NameTag_WeaponIconScale = 1.0f;                               // 0x00BA272C  (1)
float g_NameTag_WeaponIconY = 2.0f;                                   // 0x00BA2730  (2)
float g_NameTag_WeaponIconPadding = 15.0f;                            // 0x00BA2734  (15)
float g_NavTag_OffsetA = 31.0f;                                       // 0x00BA2738  (31)
float g_NavTag_OffsetB = 23.0f;                                       // 0x00BA273C  (23)
float g_NavTag_OffsetC = 23.0f;                                              // 0x00BA2740  (23)

namespace HUD
{
	// the viewport rectangle GetScreenSpacePositions returns (0..1 screen units)
	struct ScreenRect
	{
		float m_left;
		float m_top;
		float m_width;
		float m_height;
	};

	namespace
	{
		const char kWidestName[] = "WWWWWWWWWWWWWWWW";

		// kept: the scene object of a HUD object row in the tag's viewport column (a call: the hash is read before the
		// scene manager fetch at every site).
		unsigned int ObjectHash(const HUDObject* tag, int row)
		{
			return g_HUDObjectNames[row].m_hashes[tag->m_viewColumn];
		}
	}

	float HUDObject_NameTag::GetGamerTagBGSizeRatio(const HUD::NameTagParams& params)
	{
		float tagSize;
		if (params.m_maxLives > 0)
		{
			if (params.m_showLifeBar != 0)
			{
				tagSize = g_NameTag_SizeLarge;
			}
			else
			{
				tagSize = g_NameTag_SizeSmall;
			}
		}
		else
		{
			tagSize = 0.0f;
		}

		const float width = m_minWidth > tagSize ? m_minWidth : tagSize;

		float icon;
		if (params.m_weapon == -1)
		{
			icon = 0.0f;
		}
		else
		{
			icon = g_NameTag_IconSize;
		}

		float ratio;
		if (m_fullNameWidth != 0.0f)
		{
			ratio = icon + width;
			ratio = ratio / m_fullNameWidth;
		}
		else
		{
			ratio = 1.0f;
		}

		if (ratio < 0.0f)
		{
			return 0.0f;
		}
		if (ratio > 1.0f)
		{
			return 1.0f;
		}
		return ratio;
	}

	void HUDObject_NameTag::Hide(unsigned int immediate)
	{
		HUDObject::Hide(immediate);
		m_visible = 0;
	}

	void HUDObject_NameTag::Show(unsigned int immediate)
	{
		HUDObject::Show(immediate);
		m_visible = 1;
	}

	HUDObject_NavTag::HUDObject_NavTag(const char* name, unsigned int index, HUD::ObjectID id,
		HUD::ObjectID first, HUD::ObjectID second, HUD::ObjectID third)
		: HUDObject(name, index, id,
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_START),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_ON_END),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_OFF_START),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_OFF_END))
	{
		m_icon = first;
		m_marker = second;
		m_markerOutline = third;
	}

	void HUDObject_NameTag::ResetState()
	{
		m_alpha = -1.0f;
		m_allstarState = kAllstar_Off;
		m_nameChars = 1.0f;
		m_plainColour = SlColourStatic<SlColourRGBA>::WHITE;
		m_backgroundRatio = 0.0f;
		m_tagAlpha = 0.0f;
		m_pRacer = 0;
		m_fade = 0.0f;
		m_pRacerInfo = 0;
		m_lockMissing = 0;
		m_count = 0;
		m_current = HUDHash_None;
		m_currentWeapon = HUDHash_None;
		m_refresh = 1;
		m_has = 1;
		m_blinkTimer[0] = g_NameTag_ColourDefault;
		m_blinkTimer[1] = g_NameTag_ColourDefault;
		m_lifeBlink[0] = 0;
		m_blinkTimer[2] = g_NameTag_ColourDefault;
		m_lifeBlink[1] = 0;
		m_lifeBlink[2] = 0;
		sprintf_s(m_nameText.m_pBuffer, m_nameText.m_uSize, "");
	}

	void HUDObject_NameTag::Reset()
	{
		HUDObject::Reset();
		ResetState();
	}

	void HUDObject_NameTag::SetName(const char* name)
	{
		CStringGenerator* const text = &m_nameText;

		strcpy_s(m_nameText.m_pBuffer, m_nameText.m_uSize, kWidestName);
		ToolSceneManager()->ChangeTextObjectString(ObjectHash(this, m_hashes.m_text), text);
		m_fullNameWidth = static_cast<float>(static_cast<unsigned int>(ToolSceneManager()->GetStringPixelWidth(ObjectHash(this, m_hashes.m_text))));

		strcpy_s(m_nameText.m_pBuffer, m_nameText.m_uSize, "");
		ToolSceneManager()->ChangeTextObjectString(ObjectHash(this, m_hashes.m_text), text);

		strncpy_s(m_nameText.m_pBuffer, m_nameText.m_uSize, name, m_nameText.m_uSize);
		ToolSceneManager()->ChangeTextObjectString(ObjectHash(this, m_hashes.m_text), text);

		m_nameText.m_pBuffer[m_nameText.m_uSize - 1] = 0;
		m_minWidth = static_cast<float>(static_cast<unsigned int>(ToolSceneManager()->GetStringPixelWidth(ObjectHash(this, m_hashes.m_text))));
	}

	void HUDObject_NameTag::UpdateAllstar(unsigned int active)
	{
		if (active == 0)
		{
			if (m_allstarState == kAllstar_On || m_allstarState == kAllstar_Loop)
			{
				if (ToolSceneManager()->IsObjectAnimFinished(ObjectHash(this, m_hashes.m_allstar)))
				{
					m_allstarState = kAllstar_GoingOff;
					ToolSceneManager()->PlayObjectAnimByHash(ObjectHash(this, m_hashes.m_allstar), HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
				}
			}
			if (m_allstarState == kAllstar_GoingOff)
			{
				if (ToolSceneManager()->IsObjectAnimFinished(ObjectHash(this, m_hashes.m_allstar)))
				{
					m_allstarState = kAllstar_Off;
				}
			}
			return;
		}

		if (m_allstarState == kAllstar_Off)
		{
			m_allstarState = kAllstar_On;
			ToolSceneManager()->PlayObjectAnimByHash(ObjectHash(this, m_hashes.m_allstar), HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
		}
		if (m_allstarState == kAllstar_On || m_allstarState == kAllstar_Loop)
		{
			if (ToolSceneManager()->IsObjectAnimFinished(ObjectHash(this, m_hashes.m_allstar)))
			{
				m_allstarState = kAllstar_Loop;
				ToolSceneManager()->PlayObjectAnimByHash(ObjectHash(this, m_hashes.m_allstar), HUDHash_LOOP_START, HUDHash_LOOP_END, PLAYBACK_LINEAR, true);
			}
		}
	}

	void HUDObject_NameTag::UpdateLockOn(const HUD::NameTagParams& params)
	{
		const unsigned int count = params.m_numLockOns;
		if (m_lockMissing == count && m_refresh == 0)
		{
			return;
		}

		if (count == 0)
		{
			ToolSceneManager()->HideObject(ObjectHash(this, m_hashes.m_lockOn), true);
			ToolSceneManager()->HideObject(ObjectHash(this, m_hashes.m_lockOnPulse), true);
			m_lockMissing = 0;
			return;
		}

		ToolSceneManager()->ShowObject(ObjectHash(this, m_hashes.m_lockOnPulse), true);
		ToolSceneManager()->PlayObjectAnimByHash(ObjectHash(this, m_hashes.m_lockOnPulse), HUDHash_LOCK_ON, 0x49416F04, PLAYBACK_LINEAR, true);
		m_lockMissing = count;
	}
	void HUDObject_NameTag::OverrideScale(HUD::ObjectID object, float scale) const
	{
		const unsigned int hash = ObjectHash(this, static_cast<int>(object));
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(hash);
		if (state != 0)
		{
			state->m_scaleX = scale;
			state->m_scaleY = scale;
			ToolSceneManager()->SetOverrideType(ObjectHash(this, static_cast<int>(object)), OverrideType_Scale);
		}
	}

	void HUDObject_NameTag::OverrideAlpha(HUD::ObjectID object, float alpha) const
	{
		const unsigned int hash = ObjectHash(this, static_cast<int>(object));
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(hash);
		if (state != 0)
		{
			state->m_alpha = static_cast<unsigned char>(static_cast<int>(alpha * 255.0f));
			ToolSceneManager()->SetOverrideType(ObjectHash(this, static_cast<int>(object)), OverrideType_Alpha);
		}
	}
	void HUDObject_NameTag::OverrideRotation(HUD::ObjectID object, float rotation) const
	{
		const unsigned int hash = ObjectHash(this, static_cast<int>(object));
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(hash);
		if (state != 0)
		{
			state->m_rotation = rotation;
			ToolSceneManager()->SetOverrideType(ObjectHash(this, static_cast<int>(object)), OverrideType_Rotation);
		}
	}

	void HUDObject_NameTag::UpdateGamerTag(const HUD::NameTagParams& params)
	{
		const float alpha = params.m_fade * params.m_alpha;
		if (alpha != m_tagAlpha || m_refresh != 0)
		{
			m_tagAlpha = alpha;
			OverrideAlpha(static_cast<HUD::ObjectID>(m_hashes.m_text), alpha);
			OverrideAlpha(static_cast<HUD::ObjectID>(m_hashes.m_background), m_tagAlpha);
		}

		const float ratio = GetGamerTagBGSizeRatio(params);
		if (ratio != m_backgroundRatio || m_refresh != 0)
		{
			ToolSceneManager()->SetObjectLockState(ObjectHash(this, m_hashes.m_bar), true);
			ToolSceneManager()->SetObjectLockState(ObjectHash(this, m_hashes.m_hearts), true);
			ToolSceneManager()->SetObjectLockState(ObjectHash(this, static_cast<int>(m_hashes.m_hearts1)), true);
			ToolSceneManager()->SetObjectLockState(ObjectHash(this, static_cast<int>(m_hashes.m_hearts2)), true);
			ToolSceneManager()->SetObjectKeyframeByHash(ObjectHash(this, m_hashes.m_background), HUDHash_2, HUDHash_16, ratio, true);
			ToolSceneManager()->SetObjectLockState(ObjectHash(this, m_hashes.m_bar), false);
			ToolSceneManager()->SetObjectLockState(ObjectHash(this, m_hashes.m_hearts), false);
			ToolSceneManager()->SetObjectLockState(ObjectHash(this, static_cast<int>(m_hashes.m_hearts1)), false);
			ToolSceneManager()->SetObjectLockState(ObjectHash(this, static_cast<int>(m_hashes.m_hearts2)), false);
			m_backgroundRatio = ratio;
		}
	}

	void HUDObject_NameTag::SetParams(const HUD::NameTagParams& params)
	{
		if (m_on == 0)
		{
			return;
		}

		if (m_fade <= 0.0f)
		{
			m_fade = params.m_fadeIn != 0 ? g_NameTag_FadeTime : 0.0f;
		}

		bool relevant = true;
		const Racer* const racer = params.m_pRacer;
		if (racer != 0)
		{
			relevant = racer->m_alphaMul > 0.1f;
		}

		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(ObjectHash(this, m_eObjectID));
		if (state == 0)
		{
			return;
		}

		if (static_cast<int>(m_visible) != 0 && relevant && params.m_alpha != 0.0f)
		{
			UpdateGamerTag(params);
			UpdateMainObject(params, state);
			UpdateLives(params);
			UpdateLockOn(params);
			UpdateAllstar(params.m_allstar);
			UpdateIcon(params);
			m_refresh = 0;
			return;
		}

		state->m_alpha = 0;
		ToolSceneManager()->SetOverrideType(ObjectHash(this, m_eObjectID), OverrideType_Alpha);
	}

// a cleared parameter record
	NameTagParams::NameTagParams()
	{
		memset(this, 0, sizeof(NameTagParams));
	}

// Refresh flags the tag for an update; SetRacerInfo gives it a racer info: the
// racer is dropped and the tag named after the given name or the info's.
	void HUDObject_NameTag::Refresh()
	{
		m_refresh = 1;
	}

	void HUDObject_NameTag::SetRacerInfo(int info, const char* name)
	{
		m_pRacerInfo = reinterpret_cast<RacerInfo*>(info);
		if (info == 0)
		{
			return;
		}
		m_pRacer = 0;
		if (name != 0)
		{
			SetName(name);
			return;
		}
		SetName(m_pRacerInfo->m_pDisplayName);
	}

// The colour setters and the lives display. A racer with lives (the maximum, the lives left) shows either up to three hearts
// (blinking for twice the exposed blink count when newly shown) or the life bar (keyframed to the share left; a flag asks for
// the bar), tinted by the battle health colour; without lives they are hidden. The name text is tinted white for an all star,
// a fixed colour while targeted / locked, the plain health colour when the racer had lives, else the viewport's colour for a
// local player.
	void HUDObject_NameTag::OverrideColour(HUD::ObjectID object, const SlColour<0, 1, 2, 3>& colour) const
	{
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(ObjectHash(this, object));
		if (state != 0)
		{
			state->m_red = colour.m_v[0];
			state->m_green = colour.m_v[1];
			state->m_blue = colour.m_v[2];
			ToolSceneManager()->SetOverrideType(ObjectHash(this, object), OverrideType_Colour);
		}
	}

	void HUDObject_NavTag::SetMarkerColour(const SlColour<0, 1, 2, 3>& colour)
	{
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(ObjectHash(this, m_marker));
		if (state != 0)
		{
			state->m_red = colour.m_v[0];
			state->m_green = colour.m_v[1];
			state->m_blue = colour.m_v[2];
			state->m_alpha = colour.m_v[3];
			ToolSceneManager()->SetOverrideType(ObjectHash(this, m_marker), OverrideType_Colour);
		}
	}

	void HUDObject_NameTag::UpdateLives(const HUD::NameTagParams& params)
	{
		const int hearts[3] = { m_hashes.m_hearts, static_cast<int>(m_hashes.m_hearts1), static_cast<int>(m_hashes.m_hearts2) };
		const unsigned int maxLives = params.m_maxLives;
		const unsigned int lives = params.m_lives;
		const unsigned int hasLives = maxLives > 0;
		if (m_count != lives || m_has != hasLives || m_refresh != 0)
		{
			if (hasLives != 0)
			{
				if (params.m_showLifeBar != 0)
				{
					const float ratio = maxLives != 0 ? static_cast<float>(lives) / static_cast<float>(maxLives) : 0.0f;
					const SlColour<0, 1, 2, 3> tint = HUD::HUDObject_GMBattle::GetHealthColourFromRatio(ratio, 1);
					m_plainColour = HUD::HUDObject_GMBattle::GetHealthColourFromRatio(ratio, 0);
					const unsigned int bar = ObjectHash(this, m_hashes.m_bar);
					SceneManager* const keyScenes = ToolSceneManager();
					keyScenes->SetObjectKeyframeByHash(bar, HUDHash_KEYFRAME_1, 0x3AC155D2, ratio, true);
					OverrideColour(static_cast<HUD::ObjectID>(m_hashes.m_bar), tint);
					for (unsigned int i = 0; i < 3; ++i)
					{
						ToolSceneManager()->HideObject(ObjectHash(this, static_cast<int>(hearts[i])), true);
					}
				}
				else
				{
					float ratio = 0.0f;
					if (maxLives >= 2 && lives != 0)
					{
						ratio = (static_cast<float>(lives) - 1.0f) / (static_cast<float>(maxLives) - 1.0f);
					}
					const SlColour<0, 1, 2, 3> tint = HUD::HUDObject_GMBattle::GetHealthColourFromRatio(ratio, 1);
					m_plainColour = HUD::HUDObject_GMBattle::GetHealthColourFromRatio(ratio, 0);
					ToolSceneManager()->HideObject(ObjectHash(this, m_hashes.m_bar), true);
					for (unsigned int i = 1; i < 4; ++i)
					{
						const int row = hearts[i - 1];
						if (params.m_lives < i)
						{
							ToolSceneManager()->HideObject(ObjectHash(this, static_cast<int>(row)), true);
							m_lifeBlink[i - 1] = 0;
						}
						else
						{
							ToolSceneManager()->ShowObject(ObjectHash(this, static_cast<int>(row)), true);
							OverrideColour(static_cast<HUD::ObjectID>(row), tint);
							if (m_refresh == 0)
							{
								m_lifeBlink[i - 1] = g_NameTag_LifeBlinkCount * 2;
							}
						}
					}
				}
			}
			else
			{
				ToolSceneManager()->HideObject(ObjectHash(this, m_hashes.m_bar), true);
				for (unsigned int i = 0; i < 3; ++i)
				{
					ToolSceneManager()->HideObject(ObjectHash(this, static_cast<int>(hearts[i])), true);
				}
			}
		}
		for (unsigned int i = 0; i < 3; ++i)
		{
			OverrideAlpha(static_cast<HUD::ObjectID>(hearts[i]), m_tagAlpha);
		}
		OverrideAlpha(static_cast<HUD::ObjectID>(m_hashes.m_bar), m_tagAlpha);

		SlColour<0, 1, 2, 3> colour;
		colour = SlColourStatic<SlColourRGBA>::WHITE;
		if (params.m_allstar == 0)
		{
			colour = SlColourStatic<SlColourRGBA>::RED;
			if (params.m_targeted == 0 && params.m_locked == 0)
			{
				if (m_has == 0)
				{
					colour = SlColourStatic<SlColourRGBA>::WHITE;
					const Racer* const racer = params.m_pRacer;
					if (racer != 0)
					{
						const int control = racer->m_control;
						if (control != EControlType_AI && control != EControlType_RemoteAI &&
							control != EControlType_Remote)
						{
							colour.m_packed = const_cast<HUDObject_NameTag*>(this)->GetViewportColour().m_packed;
						}
					}
				}
				else
				{
					colour = m_plainColour;
				}
			}
		}
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(ObjectHash(this, m_hashes.m_frameRow));
		if (state != 0)
		{
			state->m_red = colour.m_v[0];
			state->m_green = colour.m_v[1];
			state->m_blue = colour.m_v[2];
			ToolSceneManager()->SetOverrideType(ObjectHash(this, m_hashes.m_frameRow), OverrideType_Colour);
		}
		m_nameColour = colour.m_packed;
		m_has = hasLives;
		m_count = params.m_lives;
	}
}

extern const int g_WeaponIconIndex[40] = { 4, -1, 4, 7, 4, -1, 4, -1, -1, 0, -1, 0, 0, -1, 0, -1, 15, 12, 12, -1, -1, 14, 3, 2, 5, 5, 10, -1, -1, -1, 6, 6, 8, 1, -1, -1, 4, 9, 11, 13 }; // 0x00A303C0
extern const unsigned int g_WeaponIconHashes[17] = {
	0xB3FD4EB0u, 0x616B578Cu, 0x82D094B2u, 0xFD069F09u, 0x88932C7u, 0xACFE538Eu, 0x63C30914u, 0x3B0051C1u,
	0xD7868C81u, 0x1E1FA3ACu, 0xAA1AE7C2u, 0x4AC14A4u, 0x5FCAD096u, 0x1BBCD451u, 0xE4DB7EE5u, 0x30261ECAu,    // "Droplets_Weapon_Lock_Exclamation.tga"
	0xABE448u
};                             // 0x00A30460

namespace HUD
{
	namespace
	{
		const unsigned int kIcon_Targeted = 0x54C84FBC;
		const unsigned int kIcon_Locked = 0x63C30914;
	}

	void HUDObject_NameTag::UpdateIcon(const HUD::NameTagParams& params)
	{
		bool still = true;
		unsigned int icon = HUDHash_None;
		if (params.m_targeted != 0)
		{
			icon = kIcon_Targeted;
		}
		else if (params.m_locked != 0)
		{
			icon = kIcon_Locked;
		}
		else if (m_pRacer != 0)
		{
			still = false;
			icon = static_cast<unsigned int>(m_pRacer->GetBigIconHash());
		}
		else if (m_pRacerInfo != 0)
		{
			still = false;
			icon = m_pRacerInfo->GetMiniMapIcon(params.m_driveMode);
		}
		if (icon != m_current || m_refresh != 0)
		{
			m_current = icon;
			if (icon != HUDHash_None)
			{
				ToolSceneManager()->SetNewTexture(ObjectHash(this, m_hashes.m_main), icon);
			}
		}
		float rotation;
		if (!(params.m_spin < g_NameTag_IconSpinTime) || still)
		{
			rotation = 0.0f;
		}
		else
		{
			rotation = (params.m_spin / g_NameTag_IconSpinTime) * static_cast<float>(g_NameTag_IconSpins) * kTwoPi;
		}
		OverrideRotation(static_cast<HUD::ObjectID>(m_hashes.m_main), rotation);

		unsigned int weapon = HUDHash_None;
		if (params.m_weapon != -1)
		{
			weapon = g_WeaponIconHashes[g_WeaponIconIndex[params.m_weapon]];
		}
		const float alpha = params.m_fade * params.m_alpha;
		if (m_currentWeapon == weapon && m_refresh == 0 && alpha == m_alpha)
		{
			return;
		}
		m_alpha = alpha;
		if (weapon == HUDHash_None)
		{
			ToolSceneManager()->HideObject(ObjectHash(this, m_hashes.m_weapon), true);
			ToolSceneManager()->HideObject(ObjectHash(this, m_hashes.m_weaponFrame), true);
			m_currentWeapon = HUDHash_None;
			return;
		}
		ToolSceneManager()->ShowObject(ObjectHash(this, m_hashes.m_weapon), true);
		ToolSceneManager()->ShowObject(ObjectHash(this, m_hashes.m_weaponFrame), true);
		ToolSceneManager()->SetNewTexture(ObjectHash(this, m_hashes.m_weapon), weapon);
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(ObjectHash(this, m_hashes.m_weapon));
		if (state != 0)
		{
			float size = 0.0f;
			if (params.m_maxLives != 0)
			{
				size = params.m_showLifeBar != 0 ? g_NameTag_SizeLarge : g_NameTag_SizeSmall;
			}
			const float offset = m_nameChars * g_NameTag_IconCharWidth + g_NameTag_WeaponIconPadding;
			if (size < m_minWidth)
			{
				size = m_minWidth;
			}
			state->m_blue = 0xFF;
			const float x = size + offset;
			state->m_red = 0xFF;
			state->m_green = 0xFF;
			state->m_x = x;
			const float y = g_NameTag_WeaponIconY;
			state->m_y = y;
			state->m_alpha = static_cast<unsigned char>(static_cast<int>(m_alpha * 255.0f));
			const float scale = g_NameTag_WeaponIconScale;
			state->m_scaleX = scale;
			state->m_scaleY = scale;
			state->m_x = g_NameTag_ScreenScaleX * x;
			state->m_y = y * g_NameTag_ScreenScaleY;
			ToolSceneManager()->SetOverrideType(ObjectHash(this, m_hashes.m_weapon), static_cast<OverrideType>(OverrideType_Position | OverrideType_Scale | OverrideType_Colour));
		}
		m_currentWeapon = weapon;
	}

	void HUDObject_NavTag::SetParams(const HUD::NavTagParams& params)
	{
		if (m_on == 0)
		{
			return;
		}
		SetMarkerColour(params.m_colour);
		const unsigned int icon = params.m_icon;
		ToolSceneManager()->SetNewTexture(ObjectHash(this, m_icon), icon);
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(ObjectHash(this, m_eObjectID));
		if (state == 0)
		{
			return;
		}
		float scale = (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse > 2 ? GameDatabase::m_HUDSetup->m_racerMarkers.m_fIconScale4_Player : 1.0f) * params.m_scale;
		float x = params.m_x;
		float y = params.m_y;
		const SePtr<SeWindowNode> viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(params.m_pViewRacer).Get());
		ScreenRect rect;
		HUDObject_NameTag::GetScreenSpacePositions(x, y, &rect, params.m_pViewRacer, m_viewColumn, m_eObjectID);
		state->m_x = x;
		state->m_y = y;
		state->m_z = params.m_sortIndex;
		state->m_scaleX = scale;
		state->m_scaleY = scale;
		state->m_alpha = static_cast<unsigned char>(static_cast<int>(params.m_alpha * 255.0f));
		state->m_rotation = params.m_rotation;
		const float offsetC = g_NavTag_OffsetC * scale;
		const float offsetB = -g_NavTag_OffsetB * scale;
		const float offsetA = -g_NavTag_OffsetA * scale;
		HUDObject_NameTag::OffsetXYByRotation(params.m_rotation, offsetA, offsetC, offsetB, &rect, &state->m_x, &state->m_y);
		ToolSceneManager()->SetOverrideType(ObjectHash(this, m_eObjectID), static_cast<OverrideType>(OverrideType_Position | OverrideType_Rotation | OverrideType_Scale | OverrideType_Alpha | OverrideType_Depth));
		CurrentKeyFrameState* const iconState = ToolSceneManager()->GetObjectState(ObjectHash(this, m_icon));
		if (iconState != 0)
		{
			iconState->m_rotation = -state->m_rotation;
			ToolSceneManager()->SetOverrideType(ObjectHash(this, m_icon), OverrideType_Rotation);
		}
		Show(1);
		ToolSceneManager()->SetNewTexture(ObjectHash(this, m_marker), 0xD777391A);
		ToolSceneManager()->SetNewTexture(ObjectHash(this, m_markerOutline), 0xBE7EDC6B);
	}

	void HUDObject_NameTag::UpdateMainObject(const HUD::NameTagParams& params, CurrentKeyFrameState* keyframe)
	{
		const float split = RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse > 2 ? GameDatabase::m_HUDSetup->m_racerMarkers.m_fIconScale4_Player : 1.0f;
		const float scale = params.m_scale * split;
		float x = params.m_x;
		float y = params.m_y;
		ScreenRect rect;
		GetScreenSpacePositions(x, y, &rect, params.m_pViewRacer, m_viewColumn,
			m_eObjectID);
		CurrentKeyFrameState* const state = keyframe;
		state->m_x = x;
		state->m_y = y;
		state->m_alpha = static_cast<unsigned char>(static_cast<int>(params.m_alpha * 255.0f));
		state->m_scaleX = scale;
		state->m_scaleY = scale;
		state->m_z = params.m_sortIndex;
		const float frameY = g_NameTag_FrameOffsetY;
		const float frameW = g_NameTag_IconCharWidth;
		const float frameX = g_NameTag_FrameOffsetX;
		if (m_refresh != 0)
		{
			m_lockMissing = params.m_numLockOns == 0;
			ToolSceneManager()->HideObject(ObjectHash(this, m_hashes.m_lockIcon), true);
			ToolSceneManager()->ShowObject(ObjectHash(this, m_hashes.m_frameRow), true);
			ToolSceneManager()->ShowObject(ObjectHash(this, m_hashes.m_frameRow2), true);
			ToolSceneManager()->ShowObject(ObjectHash(this, m_hashes.m_main), true);
		}
		ToolSceneManager()->SetOverrideType(ObjectHash(this, m_hashes.m_frameRow), OverrideType_None);
		const float iconScale = params.m_iconScale * split;
		m_nameChars = iconScale;
		OverrideScale(static_cast<HUD::ObjectID>(m_hashes.m_frameRow), iconScale);
		OverrideScale(static_cast<HUD::ObjectID>(m_hashes.m_main), m_nameChars);
		OverrideScale(static_cast<HUD::ObjectID>(m_hashes.m_frameRow2), m_nameChars);
		OverrideScale(static_cast<HUD::ObjectID>(m_hashes.m_allstar), m_nameChars);
		OverrideScale(static_cast<HUD::ObjectID>(m_hashes.m_lockOnPulse), m_nameChars);
		const float backOffset = g_NameTag_ScreenScaleX * 0.5f * (g_NameTag_IconCharWidth - m_nameChars * g_NameTag_IconCharWidth);
		CurrentKeyFrameState* const backState = ToolSceneManager()->GetObjectState(ObjectHash(this, m_hashes.m_background));
		if (backState != 0)
		{
			backState->m_x = -backOffset;
			ToolSceneManager()->SetOverrideType(ObjectHash(this, m_hashes.m_background), OverrideType_Position);
		}
		const float rotation = params.m_rotation + kPi;
		OverrideRotation(static_cast<HUD::ObjectID>(m_hashes.m_frameRow), rotation);
		OverrideRotation(static_cast<HUD::ObjectID>(m_hashes.m_frameRow2), rotation);
		OffsetXYByRotation(rotation, scale * frameY, frameW * scale, scale * frameX, &rect, &state->m_x, &state->m_y);
		ToolSceneManager()->SetOverrideType(ObjectHash(this, m_eObjectID), static_cast<OverrideType>(OverrideType_Position | OverrideType_Scale | OverrideType_Alpha | OverrideType_Depth));
	}

	HUDObject_NameTag::HUDObject_NameTag(const char* name, unsigned int index, HUD::ObjectID object, const HUD::NameTagSumoToolHashes& hashes)
		: HUDObject(name, index, object, HUDHash_None, HUDHash_None,
			HUDHash_None, HUDHash_None),
		m_hashes(hashes), m_nameText(0x32)
	{
		ResetState();
	}

	HUDObject_NameTag::~HUDObject_NameTag()
	{
	}

	void HUDObject_NameTag::SetRacer(Racer* racer)
	{
		m_pRacer = racer;
		if (racer == 0)
		{
			return;
		}
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
			PartyManager::IsInitialised() != 0)
		{
			SetName(PartyManager::GetMemberName(m_pRacer->m_control));
			return;
		}
		if (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI &&
			Network_IsNetworkGame())
		{
			SetName(Network_GetPlayerName(m_pRacer->m_index));
			return;
		}
		const RacerInfo* const info = m_pRacer->m_pRacerInfo;
		if (info != 0)
		{
			SetName(info->m_pDisplayName);
			return;
		}
		SetName("");
	}

	void HUDObject_NameTag::OffsetXYByRotation(float rotation, float distance, float width, float height, void* rect, float* x, float* y)
	{
		const float s = sinf(rotation);
		*x = s * distance * g_NameTag_ScreenScaleX + *x;
		const float c = cosf(rotation);
		*y = *y - g_NameTag_ScreenScaleY * (c * distance);
		const float widthAlongX = g_NameTag_ScreenScaleX * (c * width);
		const float heightAlongX = g_NameTag_ScreenScaleX * (s * height);
		const float widthAlongY = g_NameTag_ScreenScaleY * (s * width);
		const float heightAlongY = g_NameTag_ScreenScaleY * (c * height);
		const float inset = RacerMarkers::RacerMarkerService::GetSafeRatio() * 0.5f;
		const HUD::ScreenRect* const view = static_cast<const HUD::ScreenRect*>(rect);
		const float viewWidth = view->m_width;
		const float viewHeight = view->m_height;
		const float left = inset * viewWidth;
		const float top = inset * viewHeight;
		const float right = viewWidth * (1.0f - left);
		const float bottom = (1.0f - top) * viewHeight;
		const float rightReach = heightAlongX < 0.0f ? 0.0f : heightAlongX;
		float maxX = right - sqrtf(widthAlongX * widthAlongX + rightReach * rightReach);
		maxX = maxX < left ? left : (maxX > right ? right : maxX);
		const float leftReach = 0.0f < heightAlongX ? 0.0f : heightAlongX;
		float minX = left + sqrtf(leftReach * leftReach + widthAlongX * widthAlongX);
		minX = minX < left ? left : (minX > right ? right : minX);
		const float topReach = heightAlongY < 0.0f ? 0.0f : heightAlongY;
		float minY = top + sqrtf(widthAlongY * widthAlongY + topReach * topReach);
		minY = minY < top ? top : (minY > bottom ? bottom : minY);
		const float bottomReach = 0.0f < heightAlongY ? 0.0f : heightAlongY;
		float maxY = bottom - sqrtf(bottomReach * bottomReach + widthAlongY * widthAlongY);
		maxY = maxY < top ? top : (maxY > bottom ? bottom : maxY);
		*y = *y < minY ? minY : (*y > maxY ? maxY : *y);
		*x = *x < minX ? minX : (*x > maxX ? maxX : *x);
	}

	void HUDObject_NameTag::GetScreenSpacePositions(float& x, float& y, void* rect, Racer* racer, int column, HUD::ObjectID object)
	{
		float inverseScale = 0.0f;
		const unsigned int hash = g_HUDObjectNames[static_cast<int>(object)].m_hashes[column];
		const CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(hash);
		if (entry != 0)
		{
			// the scene's vertical scale (its third transform's y scale, as ControlScheme's SceneShift)
			inverseScale = entry->m_pScene->m_transforms[2].m_matrix[4];
			if (inverseScale != 0.0f)
			{
				inverseScale = 1.0f / inverseScale;
			}
		}
		const SePtr<SeWindowNode > viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer).Get());
		const SeWindowNode* const window = viewport.Get();
		if (window != 0)
		{
			const float width = window->m_rect.m_width / 1000.0f;
			const float height = window->m_rect.m_height / 1000.0f;
			x = width * x;
			y = inverseScale * (height * y);
			if (rect != 0)
			{
				const float left = window->m_rect.m_left / 1000.0f;
				const float top = window->m_rect.m_top / 1000.0f;
				HUD::ScreenRect* const view = static_cast<HUD::ScreenRect*>(rect);
				view->m_left = left;
				view->m_top = top;
				view->m_width = width;
				view->m_height = height * inverseScale;
			}
		}
	}

// Update: the fade timer runs down to zero; each of the three blinking parts (the object types, blinks left, their timers)
// with blinks left counts its timer down and, when it runs out, takes a blink (again) and is shown on even and hidden on odd
// counts (the viewport's object of its type).
	void HUDObject_NameTag::Update(float dt)
	{
		const unsigned int types[3] = { static_cast<unsigned int>(m_hashes.m_hearts), m_hashes.m_hearts1, m_hashes.m_hearts2 };
		if (m_fade > 0.0f)
		{
			const float left = m_fade - dt;
			m_fade = left;
			if (left < 0.0f)
			{
				m_fade = 0.0f;
			}
		}
		for (unsigned int i = 0; i < 3; ++i)
		{
			if (m_lifeBlink[i] == 0 || !(m_blinkTimer[i] > 0.0f))
			{
				continue;
			}
			const float left = m_blinkTimer[i] - dt;
			m_blinkTimer[i] = left;
			if (left <= 0.0f)
			{
				--m_lifeBlink[i];
				m_blinkTimer[i] = g_NameTag_ColourDefault;
				const unsigned int object = g_HUDObjectNames[types[i]].m_hashes[static_cast<unsigned int>(m_viewColumn)];
				if ((m_lifeBlink[i] & 1) == 0)
				{
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(object, true);
				}
				else
				{
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(object, true);
				}
			}
		}
	}
}
