#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeConga.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "HUDObject_GMChao.h"
#include "HUDObject_GMShinobi.h"
#include "HUDTextObject.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/TextHashes.h"
#include <stdio.h>
#include "Libraries/Race/Source/HUDInstance.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const unsigned int kPositionTextSize = 4;

		const unsigned int kKeyframe_Position = HUDHash_SINGLE;
		const unsigned int kAnim_MULTIPLE = HUDHash_MULTIPLE;
	}

	HUDObject_GMChao::HUDObject_GMChao(unsigned int index)
		: HUDObject("GMChao", index, HUD::HUD_OBJ_CAPTURE_THE_CHAO,
			HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END),
		m_positionText(kPositionTextSize)
	{
		m_visible = 1;
		m_leftScore.m_objectId = HUD::HUD_OBJ_CTC_SCORE_1;
		m_rightScore.m_objectId = HUD::HUD_OBJ_CTC_SCORE_2;
		sprintf_s(m_leftScore.m_text.m_pBuffer, m_leftScore.m_text.m_uSize, "0");
		sprintf_s(m_rightScore.m_text.m_pBuffer, m_rightScore.m_text.m_uSize, "0");
		m_leftRacer = -1;
		m_rightRacer = -1;
		m_refresh = 1;
		m_leftPosition = 0;
		m_leftValue = 0;
		m_rightPosition = 0;
		m_rightValue = 0;
	}

	HUDObject_GMChao::~HUDObject_GMChao()
	{
	}

	void HUDObject_GMChao::Reset()
	{
		HUDObject::Reset();
		sprintf_s(m_leftScore.m_text.m_pBuffer, m_leftScore.m_text.m_uSize, "0");
		sprintf_s(m_rightScore.m_text.m_pBuffer, m_rightScore.m_text.m_uSize, "0");
		m_refresh = 1;
		m_leftRacer = -1;
		m_leftPosition = 0;
		m_leftValue = 0;
		m_rightRacer = -1;
		m_rightPosition = 0;
		m_rightValue = 0;
	}

	void HUDObject_GMChao::Hide(unsigned int immediate)
	{
		HUDObject::Hide(immediate);
		m_visible = 0;
	}

	void HUDObject_GMChao::Show(unsigned int immediate)
	{
		HUDObject::Show(immediate);
		m_visible = 1;
	}

	void HUDObject_GMChao::Update(float deltaTime)
	{
		if (m_on != 0)
		{
			HUDObject::Update(deltaTime);
		}
	}

	void HUDObject_GMChao::SetIDs(int racerIndex, int rivalIndex, int, int mode)
	{
		if (m_on == 0)
		{
			return;
		}
		HUDObject_GMShinobi* const textures = reinterpret_cast<HUDObject_GMShinobi*>(this);
		unsigned int value = 0;
		if (racerIndex != -1 && RaceHandler::m_ppCar != 0 && racerIndex >= 0 && racerIndex < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[racerIndex];
			if (racer != 0)
			{
				if (mode == HUD::HUD_MSG_CHAO_SET_IDS)
				{
					value = racer->m_pRacerStats->m_numChaos;
				}
				else if (mode == HUD::HUD_MSG_CHAO_SET_IDS_2 && RaceHandler::m_pGameType != 0)
				{
					value = static_cast<Race_GameTypeConga*>(RaceHandler::m_pGameType)->m_totalScores[racerIndex];
				}
				if (value != static_cast<unsigned int>(m_leftValue) || m_refresh != 0)
				{
					m_leftValue = static_cast<int>(value);
					char buffer[32];
					sprintf(buffer, "%d", value);
					sprintf_s(m_leftScore.m_text.m_pBuffer, m_leftScore.m_text.m_uSize, buffer);
					const unsigned int hash = g_HUDObjectNames[m_leftScore.m_objectId].m_hashes[m_viewColumn];
					ToolSceneManager()->ChangeTextObjectString(hash, &m_leftScore.m_text);
				}
				const int place = racer->m_pRacerStats->m_position;
				const int position = place + 1;
				if (position != m_leftPosition || m_refresh != 0)
				{
					m_leftPosition = position;
					sprintf_s(m_positionText.m_pBuffer, m_positionText.m_uSize, "%d", position);
					const unsigned int positionObject = g_HUDObjectNames[HUD::HUD_OBJ_CTC_POS].m_hashes[m_viewColumn];
					ToolSceneManager()->ChangeTextObjectString(positionObject, &m_positionText);
					switch (place)
					{
					case 0:
						HUD_SetObjectText(m_viewColumn, HUD::HUD_OBJ_CTC_POS_SUFFIX, HASH_POS_ST);
						break;
					case 1:
						HUD_SetObjectText(m_viewColumn, HUD::HUD_OBJ_CTC_POS_SUFFIX, HASH_POS_ND);
						break;
					case 2:
						HUD_SetObjectText(m_viewColumn, HUD::HUD_OBJ_CTC_POS_SUFFIX, HASH_POS_RD);
						break;
					default:
						HUD_SetObjectText(m_viewColumn, HUD::HUD_OBJ_CTC_POS_SUFFIX, HASH_POS_TH);
						break;
					}
					if (position != 8 && position != 10)
					{
						const unsigned int positionObject = g_HUDObjectNames[HUD::HUD_OBJ_CTC_POS].m_hashes[m_viewColumn];
						SceneManager* const keyScenes = ToolSceneManager();
						keyScenes->SetToKeyframe(positionObject, kKeyframe_Position, true);
						const unsigned int suffixObject = g_HUDObjectNames[HUD::HUD_OBJ_CTC_POS_SUFFIX].m_hashes[m_viewColumn];
						SceneManager* const keyScenes2 = ToolSceneManager();
						keyScenes2->SetToKeyframe(suffixObject, kKeyframe_Position, true);
					}
					else
					{
						const unsigned int positionObject = g_HUDObjectNames[HUD::HUD_OBJ_CTC_POS].m_hashes[m_viewColumn];
						SceneManager* const keyScenes = ToolSceneManager();
						keyScenes->SetToKeyframe(positionObject, kAnim_MULTIPLE, true);
						const unsigned int suffixObject = g_HUDObjectNames[HUD::HUD_OBJ_CTC_POS_SUFFIX].m_hashes[m_viewColumn];
						SceneManager* const keyScenes2 = ToolSceneManager();
						keyScenes2->SetToKeyframe(suffixObject, kAnim_MULTIPLE, true);
					}
				}
				if (racerIndex != m_leftRacer || m_refresh != 0)
				{
					m_leftRacer = racerIndex;
					Racer* portrait = 0;
					if (RaceHandler::m_ppCar != 0 && racerIndex < RaceHandler::m_iNumCarsInRace)
					{
						portrait = RaceHandler::m_ppCar[racerIndex];
					}
					textures->SetTexture(HUD::HUD_OBJ_CTC_DROPLET_CHAR_HEAD, portrait);
				}
			}
		}
		if (rivalIndex == -1)
		{
			const unsigned int rival = g_HUDObjectNames[HUD::HUD_OBJ_CTC_2].m_hashes[m_viewColumn];
			ToolSceneManager()->HideObject(rival, true);
		}
		else
		{
			if (rivalIndex != m_rightRacer)
			{
				m_refresh = 1;
			}
			if (RaceHandler::m_ppCar != 0 && rivalIndex >= 0 && rivalIndex < RaceHandler::m_iNumCarsInRace)
			{
				Racer* const rival = RaceHandler::m_ppCar[rivalIndex];
				if (rival != 0)
				{
					if (m_visible != 0)
					{
						ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_CTC_2].m_hashes[m_viewColumn], true);
					}
					if (mode == HUD::HUD_MSG_CHAO_SET_IDS)
					{
						value = rival->m_pRacerStats->m_numChaos;
					}
					else if (mode == HUD::HUD_MSG_CHAO_SET_IDS_2 && RaceHandler::m_pGameType != 0)
					{
						value = static_cast<Race_GameTypeConga*>(RaceHandler::m_pGameType)->m_totalScores[rivalIndex];
					}
					if (value != static_cast<unsigned int>(m_rightValue) || m_refresh != 0)
					{
						m_rightValue = static_cast<int>(value);
						char buffer[32];
						sprintf(buffer, "%d", value);
						sprintf_s(m_rightScore.m_text.m_pBuffer, m_rightScore.m_text.m_uSize, buffer);
						const unsigned int hash = g_HUDObjectNames[m_rightScore.m_objectId].m_hashes[m_viewColumn];
						ToolSceneManager()->ChangeTextObjectString(hash, &m_rightScore.m_text);
					}
					if (rivalIndex != m_rightRacer || m_refresh != 0)
					{
						m_rightRacer = rivalIndex;
						if (RaceHandler::m_ppCar == 0 || RaceHandler::m_iNumCarsInRace <= rivalIndex)
						{
							textures->SetTexture(HUD::HUD_OBJ_CTC_DROPLET_CHAR_HEAD_2, 0);
						}
						else
						{
							textures->SetTexture(HUD::HUD_OBJ_CTC_DROPLET_CHAR_HEAD_2, RaceHandler::m_ppCar[rivalIndex]);
						}
					}
				}
			}
		}
		m_refresh = 0;
	}
}
