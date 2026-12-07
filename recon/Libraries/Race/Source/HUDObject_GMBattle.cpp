#include "CSizedStringGen.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "HUDObject_GMBattle.h"
#include "HUDObjectNames.h"
#include <stdio.h>
#include "CSizedStringGen.inl"
#include "SlCore/Common/SlColour.h"
#include "CurrentKeyFrameState.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/TextHashes.h"

int g_HUDBattleLifeRows[3] = { 481, 482, 483 };              // 0x00A0FDB8  object rows of the three life icons

namespace HUD
{
	namespace
	{
		const float kBlinkInterval = 0.1f;
		const unsigned int kLifeIcons = 3;
	}

	void HUDObject_GMBattle::SetLap(unsigned int lap)
	{
		if (m_value == lap && m_dirty == 0)
		{
			return;
		}

		m_value = lap;
		m_dirty = 0;

		SceneManager* const scene = ToolSceneManager();
		const unsigned int titleHash = Hash("LAP_TITLE");
		const unsigned int sceneHash = Hash("HUD_OVERLAY_SCENE");
		const char* const title = scene->GetTextString(sceneHash, titleHash);
		sprintf_s(m_lapText.m_pBuffer, m_lapText.m_uSize, "%s %d", title,
			m_value);

		const unsigned int brLap = g_HUDObjectNames[HUD::HUD_OBJ_BR_LAP].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(brLap, &m_lapText);
	}

	void HUDObject_GMBattle::SetPosition(unsigned int position)
	{
		if (m_position == position && m_positionDirty == 0)
		{
			return;
		}

		m_position = position;
		m_positionDirty = 0;
		sprintf_s(m_positionText.m_pBuffer, m_positionText.m_uSize, "%d", position);

		const unsigned int brPos = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS].m_hashes[m_viewColumn];
		SceneManager* const textScenes = ToolSceneManager();
		textScenes->ChangeTextObjectString(brPos, &m_positionText);

		switch (m_position)
		{
		case 1:
		{
			const unsigned int brPosSuffix = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS_SUFFIX].m_hashes[m_viewColumn];
			SceneManager* const textScenes2 = ToolSceneManager();
			textScenes2->ChangeTextObjectString(brPosSuffix, HASH_POS_ST);
			break;
		}
		case 2:
		{
			const unsigned int brPosSuffix = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS_SUFFIX].m_hashes[m_viewColumn];
			SceneManager* const textScenes3 = ToolSceneManager();
			textScenes3->ChangeTextObjectString(brPosSuffix, HASH_POS_ND);
			break;
		}
		case 3:
		{
			const unsigned int brPosSuffix = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS_SUFFIX].m_hashes[m_viewColumn];
			SceneManager* const textScenes4 = ToolSceneManager();
			textScenes4->ChangeTextObjectString(brPosSuffix, HASH_POS_RD);
			break;
		}
		default:
		{
			const unsigned int brPosSuffix = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS_SUFFIX].m_hashes[m_viewColumn];
			SceneManager* const textScenes5 = ToolSceneManager();
			textScenes5->ChangeTextObjectString(brPosSuffix, HASH_POS_TH);
			break;
		}
		}

		if (m_position != 8 && m_position != 10)
		{
			const unsigned int brPos = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS].m_hashes[m_viewColumn];
			SceneManager* const keyScenes = ToolSceneManager();
			keyScenes->SetToKeyframe(brPos, HUDHash_SINGLE, true);
			const unsigned int brPosSuffix = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS_SUFFIX].m_hashes[m_viewColumn];
			SceneManager* const keyScenes2 = ToolSceneManager();
			keyScenes2->SetToKeyframe(brPosSuffix, HUDHash_SINGLE, true);
		}
		else
		{
			const unsigned int brPos = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS].m_hashes[m_viewColumn];
			SceneManager* const keyScenes3 = ToolSceneManager();
			keyScenes3->SetToKeyframe(brPos, HUDHash_MULTIPLE, true);
			const unsigned int brPosSuffix = g_HUDObjectNames[HUD::HUD_OBJ_BR_POS_SUFFIX].m_hashes[m_viewColumn];
			SceneManager* const keyScenes4 = ToolSceneManager();
			keyScenes4->SetToKeyframe(brPosSuffix, HUDHash_MULTIPLE, true);
		}
	}

	HUDObject_GMBattle::HUDObject_GMBattle(unsigned int index)
		: HUDObject("GMArenaDroplet", index, HUD::HUD_OBJ_BATTLE_RACE,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_ON_END, HUDHash_ANIM_ON_START),
		m_positionText(4), m_lapText(0x10)
	{
		InternalReset();
	}

	HUDObject_GMBattle::~HUDObject_GMBattle()
	{
	}

	void HUDObject_GMBattle::InternalReset()
	{
		m_lives = 0;
		m_forceRefresh = 1;
		m_ghost = 0;
		m_dirty = 0;
		m_positionDirty = 0;
		m_position = 0;
		m_value = 0;

		for (unsigned int i = 0; i < kLifeIcons; ++i)
		{
			const unsigned int life = g_HUDObjectNames[g_HUDBattleLifeRows[i]].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(life, true);
			m_blinkTimers[i] = kBlinkInterval;
			m_lifeBlinks[i] = 0;
		}

		const unsigned int lifeBar = g_HUDObjectNames[HUD::HUD_OBJ_BR_LIFE_BAR].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(lifeBar, true);
	}

	void HUDObject_GMBattle::Reset()
	{
		HUDObject::Reset();
		InternalReset();
	}

	void HUDObject_GMBattle::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}

		HUDObject::Update(deltaTime);

		for (unsigned int i = 0; i < kLifeIcons; ++i)
		{
			float& timer = m_blinkTimers[i];
			int& count = m_lifeBlinks[i];
			if (count != 0 && timer > 0.0f)
			{
				timer = timer - deltaTime;
				if (timer <= 0.0f)
				{
					count = count - 1;
					timer = kBlinkInterval;
					const unsigned int object = g_HUDObjectNames[g_HUDBattleLifeRows[i]].m_hashes[m_viewColumn];
					if ((count & 1) == 0)
					{
						ToolSceneManager()->ShowObject(object, true);
					}
					else
					{
						ToolSceneManager()->HideObject(object, true);
					}
				}
			}
		}
	}

	void HUDObject_GMBattle::OnTransitionOnStart()
	{
		const unsigned int lifeBar = g_HUDObjectNames[HUD::HUD_OBJ_BR_LIFE_BAR].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(lifeBar, true);
	}

	void HUDObject_GMBattle::SetBigIcon(unsigned int texture)
	{
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_BR_CHAR_HEAD_2].m_hashes[static_cast<unsigned int>(m_viewColumn)];
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetNewTexture(object, texture);
	}
}

unsigned char g_HUDBattleColourFull[4] = { 0, 250, 42, 255 };           // 0x00B754E8
unsigned char g_HUDBattleColourHalf[4] = { 252, 200, 0, 255 };          // 0x00B754EC
unsigned char g_HUDBattleColourEmpty[4] = { 229, 42, 0, 255 };         // 0x00B754F0

namespace HUD
{
	namespace
	{
		const unsigned int kBlinkFrames = 0x1E;
		const unsigned int kLifeBarKeyframe = 0x3AC155D2;
	}

// The health colour: the ratio blends the empty colour into the half colour up to 0.5 and on into the full colour
// (the full colour, or the plain colour when asked) above it, alpha 0xFF. BlendHealthColour is the blend itself,
// a file-static function.
// SetLives shows a racer's lives either as up to three hearts tinted by the remaining share of lives (a ghost's hearts
// grey and faded) or, when asked for a bar, as the life bar keyframed to the share and tinted the same way; with blinking
// asked for, the hearts that are still there blink (0x1E frames). The heart texture becomes a ghost for a dead racer.
	static void BlendHealthColour(const unsigned char* empty, const unsigned char* half, const unsigned char* full,
		unsigned char* out, float ratio)
	{
		if (ratio < 0.0f)
		{
			ratio = 0.0f;
		}
		else if (ratio > 1.0f)
		{
			ratio = 1.0f;
		}
		const float halfR = static_cast<float>(half[0]) / 255.0f;
		const float halfG = static_cast<float>(half[1]) / 255.0f;
		const float halfB = static_cast<float>(half[2]) / 255.0f;
		float fromR = static_cast<float>(empty[0]) / 255.0f;
		float fromG = static_cast<float>(empty[1]) / 255.0f;
		float fromB = static_cast<float>(empty[2]) / 255.0f;
		float deltaR;
		float deltaG;
		float deltaB;
		if (!(ratio > 0.5f))
		{
			deltaR = halfR - fromR;
			deltaG = halfG - fromG;
			deltaB = halfB - fromB;
			ratio = ratio + ratio;
		}
		else
		{
			deltaR = static_cast<float>(full[0]) / 255.0f - halfR;
			deltaG = static_cast<float>(full[1]) / 255.0f - halfG;
			deltaB = static_cast<float>(full[2]) / 255.0f - halfB;
			ratio = (ratio - 0.5f) + (ratio - 0.5f);
			fromR = halfR;
			fromG = halfG;
			fromB = halfB;
		}
		out[3] = 0xFF;
		out[0] = static_cast<unsigned char>(static_cast<int>((ratio * deltaR + fromR) * 255.0f));
		out[1] = static_cast<unsigned char>(static_cast<int>((fromG + deltaG * ratio) * 255.0f));
		out[2] = static_cast<unsigned char>(static_cast<int>((ratio * deltaB + fromB) * 255.0f));
	}

	SlColour<0, 1, 2, 3> HUDObject_GMBattle::GetHealthColourFromRatio(float ratio, unsigned int tinted)
	{
		SlColour<0, 1, 2, 3> colour;
		BlendHealthColour(g_HUDBattleColourEmpty, g_HUDBattleColourHalf, tinted != 0 ? g_HUDBattleColourFull : SlColourStatic<SlColourRGBA>::WHITE.m_v,
			&colour.m_v[0], ratio);
		return colour;
	}

	void HUDObject_GMBattle::SetLives(unsigned int lives, unsigned int maxLives, unsigned int asBar, unsigned int blink, unsigned int ghost)
	{
		if (lives != m_lives || m_forceRefresh != 0 || m_ghost != ghost)
		{
			if (asBar != 0)
			{
				const unsigned int lifeBar = g_HUDObjectNames[HUD::HUD_OBJ_BR_LIFE_BAR].m_hashes[m_viewColumn];
				SceneManager* const showScenes = ToolSceneManager();
				showScenes->ShowObject(lifeBar, true);
				const float ratio = maxLives != 0 ? static_cast<float>(lives) / static_cast<float>(maxLives) : 0.0f;
				const unsigned int lifeBarKey = g_HUDObjectNames[HUD::HUD_OBJ_BR_LIFE_BAR].m_hashes[m_viewColumn];
				SceneManager* const keyScenes = ToolSceneManager();
				keyScenes->SetObjectKeyframeByHash(lifeBarKey, HUDHash_KEYFRAME_1, kLifeBarKeyframe, ratio, true);
				for (unsigned int i = 0; i < kLifeIcons; ++i)
				{
					const unsigned int icon = g_HUDObjectNames[g_HUDBattleLifeRows[i]].m_hashes[m_viewColumn];
					SceneManager* const hideScenes = ToolSceneManager();
					hideScenes->HideObject(icon, true);
				}
				SlColour<0, 1, 2, 3> colour;
				BlendHealthColour(g_HUDBattleColourEmpty, g_HUDBattleColourHalf, g_HUDBattleColourFull,
					&colour.m_v[0], ratio);
				const unsigned int stateHash = g_HUDObjectNames[HUD::HUD_OBJ_BR_LIFE_BAR].m_hashes[m_viewColumn];
				SceneManager* const stateScenes = ToolSceneManager();
				CurrentKeyFrameState* const barState = stateScenes->GetObjectState(stateHash);
				if (barState != 0)
				{
					barState->m_red = colour.m_v[0];
					barState->m_green = colour.m_v[1];
					barState->m_blue = colour.m_v[2];
					const unsigned int overrideHash = g_HUDObjectNames[HUD::HUD_OBJ_BR_LIFE_BAR].m_hashes[m_viewColumn];
					SceneManager* const overrideScenes = ToolSceneManager();
					overrideScenes->SetOverrideType(overrideHash, OverrideType_Colour);
				}
			}
			else
			{
				SlColour<0, 1, 2, 3> colour;
				colour = SlColourStatic<SlColourRGBA>::WHITE;
				if (ghost != 0)
				{
					const unsigned int stateHash2 = g_HUDObjectNames[HUD::HUD_OBJ_BATTLE_RACE].m_hashes[m_viewColumn];
					SceneManager* const stateScenes2 = ToolSceneManager();
					CurrentKeyFrameState* const raceState = stateScenes2->GetObjectState(stateHash2);
					if (raceState != 0)
					{
						raceState->m_alpha = 0x78;
						const unsigned int overrideHash2 = g_HUDObjectNames[HUD::HUD_OBJ_BATTLE_RACE].m_hashes[m_viewColumn];
						SceneManager* const overrideScenes2 = ToolSceneManager();
						overrideScenes2->SetOverrideType(overrideHash2, OverrideType_Alpha);
					}
				}
				else
				{
					const unsigned int stateHash3 = g_HUDObjectNames[HUD::HUD_OBJ_BATTLE_RACE].m_hashes[m_viewColumn];
					SceneManager* const stateScenes3 = ToolSceneManager();
					CurrentKeyFrameState* const raceState = stateScenes3->GetObjectState(stateHash3);
					if (raceState != 0)
					{
						raceState->m_alpha = 0xFF;
						const unsigned int overrideHash3 = g_HUDObjectNames[HUD::HUD_OBJ_BATTLE_RACE].m_hashes[m_viewColumn];
						SceneManager* const overrideScenes3 = ToolSceneManager();
						overrideScenes3->SetOverrideType(overrideHash3, OverrideType_Alpha);
					}
					const float ratio = maxLives > 1 && lives != 0 ?
						(static_cast<float>(lives) - 1.0f) / (static_cast<float>(maxLives) - 1.0f) : 0.0f;
					BlendHealthColour(g_HUDBattleColourEmpty, g_HUDBattleColourHalf, g_HUDBattleColourFull,
						&colour.m_v[0], ratio);
				}
				for (unsigned int i = 0; i < kLifeIcons; ++i)
				{
					const unsigned int stateHash4 = g_HUDObjectNames[g_HUDBattleLifeRows[i]].m_hashes[m_viewColumn];
					SceneManager* const stateScenes4 = ToolSceneManager();
					CurrentKeyFrameState* const iconState = stateScenes4->GetObjectState(stateHash4);
					if (iconState != 0)
					{
						iconState->m_red = colour.m_v[0];
						iconState->m_green = colour.m_v[1];
						iconState->m_blue = colour.m_v[2];
						const unsigned int overrideHash4 = g_HUDObjectNames[g_HUDBattleLifeRows[i]].m_hashes[m_viewColumn];
						SceneManager* const overrideScenes4 = ToolSceneManager();
						overrideScenes4->SetOverrideType(overrideHash4, OverrideType_Colour);
					}
				}
				if (blink != 0)
				{
					if (static_cast<int>(lives) < 0)
					{
						lives = 0;
					}
					else if (3 < static_cast<int>(lives))
					{
						lives = 3;
					}
					unsigned int shown = m_lives;
					if (static_cast<int>(shown) < 0)
					{
						shown = 0;
					}
					else if (3 < static_cast<int>(shown))
					{
						shown = 3;
					}
					m_lives = shown;
					m_lifeBlinks[0] = lives < 1 ? 0 : kBlinkFrames;
					m_lifeBlinks[1] = lives < 2 ? 0 : kBlinkFrames;
					m_lifeBlinks[2] = lives < 3 ? 0 : kBlinkFrames;
				}
				for (unsigned int i = 1; i <= 3; ++i)
				{
					const unsigned int object = g_HUDObjectNames[g_HUDBattleLifeRows[i - 1]].m_hashes[m_viewColumn];
					if (lives < i)
					{
						ToolSceneManager()->HideObject(object, true);
					}
					else
					{
						ToolSceneManager()->ShowObject(object, true);
					}
				}
				const unsigned int lifeBar = g_HUDObjectNames[HUD::HUD_OBJ_BR_LIFE_BAR].m_hashes[m_viewColumn];
				ToolSceneManager()->HideObject(lifeBar, true);
			}
		}
		if (m_ghost != ghost || m_forceRefresh != 0)
		{
			const unsigned int texture = Hash(ghost == 0 ? "HUD_Battle_Heart.tga" : "HUD_Battle_Ghost.tga");
			ToolSceneManager()->SetNewTexture(g_HUDObjectNames[HUD::HUD_OBJ_BR_CHAR_HEAD_2].m_hashes[m_viewColumn], texture);
		}
		m_lives = lives;
		m_forceRefresh = 0;
		m_ghost = ghost;
	}

// 0x00713860: forwards to HUD::HUDObject::StartTransition (0x00711AB0)
	void HUDObject_GMBattle::StartTransition(unsigned int value)
	{
		this->::HUD::HUDObject::StartTransition(value);
	}
}
