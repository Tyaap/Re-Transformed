// The versus mode's score panel (HUD object row 0x183): the faces of the racers that are still
// in (winner rows 0x187..0x184 / 0x189..0x18C) and out (loser rows 0x18E..0x192), shown or hidden
// with keyframes, and the lives. The versus bar (row 0x193) has five racer markers (rows
// 0x194, 0x196..0x199 with faces in 0x195, 0x19A..0x19D) placed by a -1..1 value and blinking
// once a racer is a full lead (|value| >= 1) ahead; a marker hides at |value| >= 100. Markers that
// were not set in a frame are hidden. With an alternative (tablet) control active the bar is
// shown and moved by the tablet layout's versus offset.
#include "HUDObject_GMVersusScore.h"
#include "CSizedStringGen.inl"
#include "CurrentKeyFrameState.h"
#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "GameDatabase.h"
#include "HUDSetup.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeConga.h"
#include "Racer.h"
#include "CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "User.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_GMChao.h"
#include "HUDObject_GMShinobi.h"
#include "HUDObject_GMVersusBar.h"
#include "HUDObject_LetterBox.h"
#include "HUDTextObject.h"
#include "TabletSetup.h"
#include "HUDObjectNames.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_FramePositions.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <stdio.h>

namespace
{
	const unsigned int kStringSize = 64;
	const unsigned int kKeyframe_Hidden = HUDHash_OFF;
	const unsigned int kKeyframe_Shown = HUDHash_ON;
}

int g_HUDVersusBarFaces[5] = { 405, 410, 411, 412, 413 };  // 0x00B75EBC
int g_HUDVersusBarMarkers[5] = { 404, 406, 407, 408, 409 };  // 0x00B75F8C

// a racer's big icon, or 0 when there is no such racer
unsigned int VersusGetFaceHash(unsigned int racer)
{
	Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car != 0)
	{
		return static_cast<unsigned int>(car->GetBigIconHash());
	}
	return 0;
}

namespace HUD
{
	void HUDObject_GMVersusScore::Reset()
	{
		HUDObject::Reset();
		m_wins = 0;
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
	}

	void HUDObject_GMVersusScore::swapFaceLoser(unsigned int slot, unsigned int racer)
	{
		int rows[5];
		rows[0] = 398;
		rows[1] = 399;
		rows[2] = 400;
		rows[3] = 401;
		rows[4] = 402;
		const unsigned int face = VersusGetFaceHash(racer);
		if (face != 0)
		{
			const unsigned int hash = g_HUDObjectNames[rows[slot]].m_hashes[m_viewColumn];
			ToolSceneManager()->SetNewTexture(hash, face);
		}
	}

	void HUDObject_GMVersusScore::swapFace(unsigned int slot, unsigned int racer)
	{
		int rows[5];
		rows[0] = 391;
		rows[1] = 390;
		rows[2] = 389;
		rows[3] = 388;
		rows[4] = 0;
		if (slot >= 4)
		{
			return;
		}
		const unsigned int face = VersusGetFaceHash(racer);
		if (face != 0)
		{
			const unsigned int hash = g_HUDObjectNames[rows[slot]].m_hashes[m_viewColumn];
			ToolSceneManager()->SetNewTexture(hash, face);
		}
	}

	HUDObject_GMVersusScore::HUDObject_GMVersusScore(unsigned int index)
		: HUDObject("GMVersusScore", index, HUD::HUD_OBJ_VERSES_NUMBERS,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END),
		m_text(kStringSize)
	{
		m_wins = 0;
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
	}

	HUDObject_GMVersusScore::~HUDObject_GMVersusScore()
	{
	}

	// "wins" racers are still in, the rest of "total" are out; the human racers come first in the
	// car list, so the faces start after them
	void HUDObject_GMVersusScore::SetOpponent(int wins, unsigned int total)
	{
		if (m_on == 0)
		{
			return;
		}
		m_wins = wins;
		if (wins < 0)
		{
			m_wins = 0;
		}
		if (wins > 4)
		{
			return;
		}
		int losers[5];
		int winnersA[5];
		int winnersB[5];
		winnersA[0] = 391;
		winnersA[1] = 390;
		winnersA[2] = 389;
		winnersA[3] = 388;
		winnersA[4] = 0;
		winnersB[0] = 393;
		winnersB[1] = 394;
		winnersB[2] = 395;
		winnersB[3] = 396;
		winnersB[4] = 0;
		losers[0] = 398;
		losers[1] = 399;
		losers[2] = 400;
		losers[3] = 401;
		losers[4] = 402;
		for (unsigned int i = 0; i < 5; ++i)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetToKeyframe(g_HUDObjectNames[losers[i]].m_hashes[m_viewColumn], kKeyframe_Hidden, true);
		}
		if (total != static_cast<unsigned int>(wins))
		{
			unsigned int i = 0;
			do
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetToKeyframe(g_HUDObjectNames[losers[i]].m_hashes[m_viewColumn], kKeyframe_Shown, true);
				++i;
			} while (i < total - wins);
		}
		for (int i = 0; i < 4; ++i)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetToKeyframe(g_HUDObjectNames[winnersA[i]].m_hashes[m_viewColumn], kKeyframe_Hidden, true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetToKeyframe(g_HUDObjectNames[winnersB[i]].m_hashes[m_viewColumn], kKeyframe_Hidden, true);
		}
		for (int i = 0; i < wins; ++i)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetToKeyframe(g_HUDObjectNames[winnersA[i]].m_hashes[m_viewColumn], kKeyframe_Shown, true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetToKeyframe(g_HUDObjectNames[winnersB[i]].m_hashes[m_viewColumn], kKeyframe_Shown, true);
		}
		const int humans = RaceHandler::GetNumHumanRacers();
		unsigned int winner = 0;
		unsigned int loser = 0;
		for (unsigned int i = 0; i < total; ++i)
		{
			if (i < static_cast<unsigned int>(wins))
			{
				swapFace(winner, i + humans);
				++winner;
			}
			else
			{
				swapFaceLoser(loser, i + humans);
				++loser;
			}
		}
	}

	void HUDObject_GMVersusScore::SetLives(int lives, int opponentLives)
	{
		if (m_on == 0)
		{
			return;
		}
		int rows[10];
		rows[0] = 388;
		rows[1] = 389;
		rows[2] = 390;
		rows[3] = 391;
		rows[4] = 392;
		rows[5] = 398;
		rows[6] = 399;
		rows[7] = 400;
		rows[8] = 401;
		rows[9] = 402;
		for (int i = 0; i < 5; ++i)
		{
			const unsigned int life = g_HUDObjectNames[rows[i]].m_hashes[m_viewColumn];
			if (i < lives)
			{
				ToolSceneManager()->ShowObject(life, true);
			}
			else
			{
				ToolSceneManager()->HideObject(life, true);
			}
			const unsigned int opponent = g_HUDObjectNames[rows[i + 5]].m_hashes[m_viewColumn];
			if (i < opponentLives)
			{
				ToolSceneManager()->ShowObject(opponent, true);
			}
			else
			{
				ToolSceneManager()->HideObject(opponent, true);
			}
		}
	}

	void HUDObject_GMVersusBar::OnTransitionOnStart()
	{
		Hide(1);
	}

	HUDObject_GMVersusBar::HUDObject_GMVersusBar(unsigned int index)
		: HUDObject("HUDObject_GMVersusBar", index, HUD::HUD_OBJ_VERSUS_GAUGE,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
		for (int i = 0; i < 5; ++i)
		{
			m_active[i] = 0;
			m_blink[i] = 0;
		}
		m_timer = 0.0f;
		m_baseX = 0.0f;
		m_baseY = 0.0f;
	}

	// the bar's position override is dropped
	void HUDObject_GMVersusBar::Reset()
	{
		const unsigned int bar = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
		const unsigned int type = ToolSceneManager()->GetOverrideType(bar);
		const unsigned int again = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
		ToolSceneManager()->SetOverrideType(again, static_cast<OverrideType>(type & ~OverrideType_Position));
	}

	void HUDObject_GMVersusBar::Update(float)
	{
		m_timer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_timer;
		for (int i = 0; i < 5; ++i)
		{
			if (m_active[i] == 0)
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetToKeyframe(g_HUDObjectNames[g_HUDVersusBarMarkers[i]].m_hashes[m_viewColumn], kKeyframe_Hidden, true);
			}
		}
		Racer* const racer = RaceHandler::GetCarForViewport(m_viewColumn);
		::User* const user = racer != 0 ? racer->m_pUser : 0;
		if (user == 0)
		{
			if (m_baseX != 0.0f || m_baseY != 0.0f)
			{
				SetObjectOverride2(m_eObjectID, m_baseX, m_baseY);
			}
			return;
		}
		if (user->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Pad)
		{
			return;
		}
		if (m_baseX == 0.0f && m_baseY == 0.0f)
		{
			const unsigned int shown = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];   // read before the scene manager is fetched
			if (!ToolSceneManager()->IsObjectActive(shown))
			{
				Show(1);
				const unsigned int bar = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];
				const CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(bar);
				if (state != 0)
				{
					m_baseX = state->m_x;
					m_baseY = state->m_y;
				}
			}
			else
			{
				Hide(1);
			}
		}
		if (m_baseX != 0.0f || m_baseY != 0.0f)
		{
			float x = 0.0f;
			float y = 0.0f;
			GameDatabase::m_HUDSetup->m_tablet.GetVersusOffset(&x, &y);
			const float offsetY = m_baseY + y;
			const float offsetX = m_baseX + x;
			SetObjectOverride2(m_eObjectID, offsetX, offsetY);
		}
	}

	// places a racer's marker: its face (slot 0 is the player's, without a marker) and its position
	// on the bar from a -1..1 value
	void HUDObject_GMVersusBar::SetRacerInfo(unsigned int slot, unsigned int racer, float value)
	{
		if (slot >= 5)
		{
			return;
		}
		Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
		if (car != 0)
		{
			const int face = car->GetBigIconHash();
			if (face != 0)
			{
				const unsigned int hash = g_HUDObjectNames[g_HUDVersusBarFaces[slot]].m_hashes[m_viewColumn];
				ToolSceneManager()->SetNewTexture(hash, static_cast<unsigned int>(face));
			}
		}
		if (slot != 0)
		{
			m_blink[slot] = 0;
			const float distance = fabsf(value);
			if (100.0 <= distance)
			{
				const unsigned int marker = g_HUDObjectNames[g_HUDVersusBarMarkers[slot]].m_hashes[m_viewColumn];
				ToolSceneManager()->HideObject(marker, true);
			}
			if (distance >= 1.0f)
			{
				m_blink[slot] = 1;
			}
			if (value > -1.0f)
			{
				if (value > 1.0f)
				{
					value = 1.0f;
				}
			}
			else
			{
				value = -1.0f;
			}
			const unsigned int marker = g_HUDObjectNames[g_HUDVersusBarMarkers[slot]].m_hashes[m_viewColumn];
			ToolSceneManager()->SetObjectKeyframeByHash(marker, HUDHash_KEYFRAME_1, DESC_KEYFRAME_RATIO_END,
				((value + 1.0f) * 0.5f), true);
			SumoToolFrame_TrackHeld(marker);  // not in the original: the marker moves at the frame's time (ST_FramePositions.h)
			if (m_blink[slot] != 0 && static_cast<float>(fmod(static_cast<double>(m_timer), 0.25)) > 0.125f)
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetToKeyframe(g_HUDObjectNames[g_HUDVersusBarMarkers[slot]].m_hashes[m_viewColumn], kKeyframe_Hidden, true);
			}
		}
		m_active[slot] = 1;
	}

	HUDObject_LetterBox::HUDObject_LetterBox(unsigned int index)
		: HUDObject("HUDObject_LetterBox", index, HUD::HUD_OBJ_LETTERBOX,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END)
	{
	}

	// 0x007168C0 folded into HUD::HUDObject_GMChao::Update on PC (identical code)
	void HUDObject_GMVersusScore::Update(float deltaTime)
	{
		if (m_on != 0)
		{
			HUDObject::Update(deltaTime);
		}
	}
}
