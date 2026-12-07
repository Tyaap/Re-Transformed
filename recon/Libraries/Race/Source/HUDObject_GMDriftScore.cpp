// The drift score game mode's score counter (object row 0x181): the text "+ <score>" is rebuilt every update and shown
// through a CSizedStringGen (size and a 0x40 byte buffer). The score is a float and a countdown fades the text out when it
// reaches zero (set to -1 afterwards, and the score id reset to -1).
// kObjectID_DriftScore, the table names ::HUD::HUD_OBJ_CENTRAL_TIME_SCORE (g_HUDObjectNames) /::HUD::HUD_OBJ_DRIFT_TIMER
// (g_HUDObjectNames) (per view object hashes) and the field meanings are descriptive; the animation hashes are the hide
// animation hashes.
#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_GMDriftScore.h"
#include "HUDObjectNames.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <stdio.h>

namespace HUD
{
	namespace
	{
		const unsigned int kStringSize = 0x40;
		const unsigned int kNoScoreId = 0xFFFFFFFF;
	}

	HUDObject_GMDriftScore::HUDObject_GMDriftScore(unsigned int index)
		: HUDObject("GMDriftScore", index, HUD::HUD_OBJ_DRIFT_TIMER,
			HUDHash_ANIM_ON_START,
			HUDHash_ANIM_ON_END,
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_OFF_START),
			static_cast<GenHashTable_HUDHashes>(HUDHash_ANIM_OFF_END)),
		m_text(kStringSize)
	{
		m_score = 0.0f;
		m_fadeTime = 0.0f;
		m_scoreId = kNoScoreId;
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
	}

	HUDObject_GMDriftScore::~HUDObject_GMDriftScore()
	{
	}

	void HUDObject_GMDriftScore::Reset()
	{
		HUDObject::Reset();
		m_score = 0.0f;
		m_fadeTime = 0.0f;
		m_scoreId = kNoScoreId;
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, "");
	}

	void HUDObject_GMDriftScore::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}

		HUDObject::Update(deltaTime);

		char text[32];
		sprintf_s(text, sizeof(text), "+ %.0f", static_cast<double>(m_score));
		sprintf_s(m_text.m_pBuffer, m_text.m_uSize, text);

		const unsigned int centralTimeScore = g_HUDObjectNames[HUD::HUD_OBJ_CENTRAL_TIME_SCORE].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(centralTimeScore, &m_text);

		if (m_fadeTime > 0.0f)
		{
			m_fadeTime = m_fadeTime - deltaTime;
			if (m_fadeTime <= 0.0f)
			{
				const unsigned int driftTimer = g_HUDObjectNames[HUD::HUD_OBJ_DRIFT_TIMER].m_hashes[m_viewColumn];
				ToolSceneManager()->PlayObjectAnimByHash(driftTimer, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
				m_fadeTime = -1.0f;
			}
		}
		else if (m_fadeTime != -1.0f)
		{
			m_scoreId = kNoScoreId;
		}
	}
	void HUDObject_GMDriftScore::SetScore(float score, int multiplier)
	{
		if (m_on == 0)
		{
			return;
		}
		m_score = score;
		if (score < 0.0f)
		{
			m_score = 0.0f;
		}
		m_scoreId = multiplier;
	}

	void HUDObject_GMDriftScore::SetTimer(float score, float fadeTime)
	{
		if (m_on != 0)
		{
			m_score = score;
			m_fadeTime = fadeTime;
		}
	}
}
