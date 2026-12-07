// The shinobi mode's score panel (HUD object row 0x1C5, 0x94 bytes like HUDObject_GMChao): the
// racer's position (text and a 1st/2nd/3rd/nth label), the racer's and a rival's portraits and
// scores. The racer's score counts up towards the real one in steps of 100, 10 or 1 every
// COUNDOWNTIME (0.1) seconds, shown in yellow while it is counting.
//
// The table names g_HUDGMShinobi* (per viewport scene
// object hashes), HUDTextObject and the member names are descriptive.
#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_GMShinobi.h"
#include "HUDTextObject.h"
#include "HUDObjectNames.h"
#include "SlCore/Common/SlColour.h"
#include "Libraries/Race/Source/TextHashes.h"
#include <stdio.h>
#include "Libraries/Race/Source/HUDInstance.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

extern const float g_HUDGMShinobi_COUNDOWNTIME = 0.1f;                       // 0x00A0FF6C (0.1)

namespace HUD
{
	namespace
	{
		const unsigned int kPositionTextSize = 4;
		const int kDefaultTextObject = 0x229;
		const unsigned int kTextObjectSize = 0x20;
	}

	HUDTextObject::HUDTextObject()
		: m_objectId(kDefaultTextObject), m_text(kTextObjectSize)
	{
	}

	HUDObject_GMShinobi::HUDObject_GMShinobi(unsigned int index)
		: HUDObject("GMShinobi", index, HUD::HUD_OBJ_SHINOBI_DRC,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END),
		m_positionText(kPositionTextSize)
	{
		m_leftScore.m_objectId = HUD::HUD_OBJ_SHINOBI_SCORE_1;
		m_rightScore.m_objectId = HUD::HUD_OBJ_SHINOBI_SCORE_2;
		InternalReset();
	}

	HUDObject_GMShinobi::~HUDObject_GMShinobi()
	{
	}

	void HUDObject_GMShinobi::InternalReset()
	{
		sprintf_s(m_leftScore.m_text.m_pBuffer, m_leftScore.m_text.m_uSize, "0");
		sprintf_s(m_rightScore.m_text.m_pBuffer, m_rightScore.m_text.m_uSize, "0");
		m_isVisible = 1;
		m_racer = -1;
		m_shownCount = 0;
		m_shownScore = 0;
		m_lastScore = 0;
		m_lastIndex = -1;
		m_flashCount = 0;
		m_flashTimer = 0;
	}

	void HUDObject_GMShinobi::Reset()
	{
		HUDObject::Reset();
		InternalReset();
	}

	// counts the shown score towards the racer's score
	void HUDObject_GMShinobi::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);
		const int index = m_racer;
		if (index == -1 || RaceHandler::m_ppCar == 0 || index < 0 || RaceHandler::m_iNumCarsInRace <= index)
		{
			return;
		}
		Racer* const racer = RaceHandler::m_ppCar[index];
		if (racer == 0)
		{
			return;
		}
		const int score = racer->m_pRacerStats->m_score;
		HUD_SetObjectColour(m_viewColumn, m_leftScore.m_objectId, SlColour<0, 1, 2, 3>(0xFF, 0xFF, 0xFF, 0xFF));
		if (m_shownScore != score)
		{
			if (0.05f < m_countTimer)
			{
				HUD_SetObjectColour(m_viewColumn, m_leftScore.m_objectId, SlColour<0, 1, 2, 3>(0x00, 0xE3, 0xFF, 0xFF));
			}
			if (m_countTimer > 0.0f)
			{
				m_countTimer = m_countTimer - deltaTime;
			}
			if (m_countTimer <= 0.0f)
			{
				const int shown = m_shownScore;
				m_countTimer = g_HUDGMShinobi_COUNDOWNTIME;
				const int difference = score - shown;
				if (difference > 100)
				{
					m_shownScore = shown + 100;
				}
				else if (difference > 10)
				{
					m_shownScore = shown + 10;
				}
				else if (difference > 0)
				{
					m_shownScore = shown + 1;
				}
				else
				{
					m_shownScore = score;
				}
			}
		}
		char buffer[32];
		sprintf_s(buffer, sizeof(buffer), "%d", m_shownScore);
		sprintf_s(m_leftScore.m_text.m_pBuffer, m_leftScore.m_text.m_uSize, buffer);
		ToolSceneManager()->ChangeTextObjectString(g_HUDObjectNames[m_leftScore.m_objectId].m_hashes[m_viewColumn], &m_leftScore.m_text);
	}

	// the racer (position, label, portrait) and the rival (score, portrait)
	void HUDObject_GMShinobi::SetShinobiIDs(int racerIndex, int rivalIndex)
	{
		if (m_on == 0 || racerIndex == -1)
		{
			return;
		}
		Racer* const racer = RaceHandler::GetCar(racerIndex);
		Racer* const rival = RaceHandler::GetCar(rivalIndex);
		if (racer == 0 || rival == 0)
		{
			return;
		}
		m_racer = racerIndex;
		const int position = racer->m_pRacerStats->m_position;
		const int score = racer->m_pRacerStats->m_score;
		if (score != m_lastScore)
		{
			m_lastScore = score;
			ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_FLARE_01_2].m_hashes[m_viewColumn], HUDHash_ANIM_START, HUDHash_ANIM_END,
				PLAYBACK_LINEAR, true);
		}
		sprintf_s(m_positionText.m_pBuffer, m_positionText.m_uSize, "%d", position + 1);
		const unsigned int positionObject = g_HUDObjectNames[HUD::HUD_OBJ_SHINOBI_POS].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(positionObject, &m_positionText);
		unsigned int label;
		switch (position)
		{
		case 0:
			label = HASH_POS_ST;
			break;
		case 1:
			label = HASH_POS_ND;
			break;
		case 2:
			label = HASH_POS_RD;
			break;
		default:
			label = HASH_POS_TH;
			break;
		}
		HUD_SetObjectText(m_viewColumn, HUD::HUD_OBJ_SHINOBI_POS_SUFFIX, label);
		SetTexture(HUD::HUD_OBJ_SHINOBI_DROPLET_CHAR_HEAD, RaceHandler::GetCar(racerIndex));
		char buffer[32];
		sprintf_s(buffer, sizeof(buffer), "%d", rival->m_pRacerStats->m_score);
		sprintf_s(m_rightScore.m_text.m_pBuffer, m_rightScore.m_text.m_uSize, buffer);
		const unsigned int rightScore = g_HUDObjectNames[m_rightScore.m_objectId].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(rightScore, &m_rightScore.m_text);
		SetTexture(HUD::HUD_OBJ_SHINOBI_DROPLET_CHAR_HEAD_2, RaceHandler::GetCar(rivalIndex));
		ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_SHINOBI_2].m_hashes[m_viewColumn], true);
		ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_SHINOBI_1].m_hashes[m_viewColumn], true);
	}

	// a racer's big icon on a HUD object row
	void HUDObject_GMShinobi::SetTexture(ObjectID object, Racer* racer)
	{
		if (racer != 0 && racer->m_pRacerInfo != 0)
		{
			const unsigned int hash = g_HUDObjectNames[object].m_hashes[m_viewColumn];
			ToolSceneManager()->SetNewTexture(hash, static_cast<unsigned int>(racer->GetBigIconHash()));
		}
	}
}
