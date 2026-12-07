// The "1st / 2nd / ..." race position display. The HUD scene has, per player view (column), the main object, two text
// objects (the new and the previous position, so that a change can slide one into the other), the lap counter pieces and
// the position text; SetPosition plays the slide animation up or down (and the "9 or worse" colour change) when the
// position changes.
// Identifiers that are not from the matched symbols are descriptive guesses: the members named in w31.overrides.csv
// (m_positionString, m_previousString, m_lapString, m_uPosition, m_unknown6C, m_bUpdated, m_bShown; CSizedStringGen's m_uSize /
// m_pBuffer), the g_HUDPosition* tables (rows of per view object hashes; what each scene object is was inferred from how it
// is used), kKeyframe_* / kAnim_* / kText_* (name hashes whose strings are not known), kRowText*, GetSceneManager and all
// locals.
// The CSizedStringGen constructor: the vtable store, two zeroed words, the size 4 and a one-byte buffer from the global
// allocator holding an empty string.
#include "CSizedStringGen.inl"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "GameEventTypeHashes.h"
#include "HUDObject_Position.h"
#include "HUDObjectNames.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <stdio.h>

// RaceHandler statics
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/TextHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD
{
	namespace
	{
		const unsigned int kStringBufferSize = 4;

		const unsigned int kKeyframe_Good = HUDHash_SINGLE;
		const unsigned int kKeyframe_LapStart = HUDHash_0;
		const unsigned int kKeyframe_LapEnd = HUDHash_20;
		const unsigned int kAnim_SlideUpFrom = 0x72D7DF05;
		const unsigned int kAnim_SlideUpTo = 0x2E9A7B52;

		const int kWorstPosition = 10;
		const int kGoodPositions = 9;       // better than this selects the "good" colour keyframe
	}

	HUDObject_Position::HUDObject_Position(unsigned int index)
		: HUDObject("Position", index, HUD::HUD_OBJ_POS_GROUP,
			HUDHash_ANIM_ON_START,
			HUDHash_ANIM_ON_END,
			HUDHash_ANIM_OFF_START,
			HUDHash_ANIM_OFF_END),
		m_positionString(kStringBufferSize),
		m_previousString(kStringBufferSize),
		m_lapString(kStringBufferSize)
	{
		m_unknown6C = 0;
		m_uPosition = 0;
		m_bUpdated = 0;
	}

	HUDObject_Position::~HUDObject_Position()
	{
	}

	void HUDObject_Position::Reset()
	{
		HUDObject::Reset();
		m_unknown6C = 0;
		m_uPosition = 0;
		m_bUpdated = 0;

		sprintf_s(m_positionString.m_pBuffer, m_positionString.m_uSize, "");
		sprintf_s(m_previousString.m_pBuffer, m_previousString.m_uSize, "");
		sprintf_s(m_lapString.m_pBuffer, m_lapString.m_uSize, "");

		const unsigned int posText1 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TEXT_1].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(posText1, &m_positionString);
		const unsigned int posText2 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TEXT_2].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(posText2, &m_previousString);
		const unsigned int lapText1 = g_HUDObjectNames[HUD::HUD_OBJ_LAP_TEXT_1].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(lapText1, &m_lapString);
		const unsigned int posTitleText1 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TITLE_TEXT_1].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(posTitleText1, HASH_POS_TH);
		const unsigned int posTitleText2 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TITLE_TEXT_2].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(posTitleText2, HASH_POS_TH);
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_LAP_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->SetToKeyframe(object, HUDHash_ANIM_END, true);
		const unsigned int posGroupRing = g_HUDObjectNames[HUD::HUD_OBJ_POS_GROUP_RING].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(posGroupRing, true);
		m_bShown = 0;
	}

	void HUDObject_Position::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);

		if (m_bUpdated != 0)
		{
			return;
		}
		m_bUpdated = 1;

		if ((RaceHandler::m_pGameType != 0 && RaceHandler::m_pGameType->DisablePositionLaps() != 0) || RaceHandler::m_eRaceType == ::eRaceType_Arena)
		{
			const unsigned int middle = g_HUDObjectNames[HUD::HUD_OBJ_MIDDLE].m_hashes[m_viewColumn];
			ToolSceneManager()->SetToKeyframe(middle, HUDHash_ANIM_START, true);
			const unsigned int end = g_HUDObjectNames[HUD::HUD_OBJ_END].m_hashes[m_viewColumn];
			ToolSceneManager()->SetToKeyframe(end, HUDHash_ANIM_START, true);
		}
		else
		{
			const unsigned int middle = g_HUDObjectNames[HUD::HUD_OBJ_MIDDLE].m_hashes[m_viewColumn];
			ToolSceneManager()->SetToKeyframe(middle, HUDHash_ANIM_END, true);
			const unsigned int end = g_HUDObjectNames[HUD::HUD_OBJ_END].m_hashes[m_viewColumn];
			ToolSceneManager()->SetToKeyframe(end, HUDHash_ANIM_END, true);
		}
	}

	void HUDObject_Position::Hide(unsigned int immediate)
	{
		HUDObject::Hide(immediate);
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_LAP_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(object, immediate != 0);
	}

	void HUDObject_Position::Show(unsigned int immediate)
	{
		HUDObject::Show(immediate);

		bool allowed = true;
		if (RaceHandler::m_pGameType != 0 && RaceHandler::m_pGameType->DisablePositionLaps() != 0)
		{
			allowed = false;
		}
		if (RaceHandler::m_eRaceType != ::eRaceType_Arena && RaceHandler::m_pCurrentEvent->m_nameHash != HASH_RingRace &&
			allowed && m_on != 0)
		{
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_LAP_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->ShowObject(object, immediate != 0);
		}
		m_bShown = 1;
	}

	void HUDObject_Position::Disable()
	{
		m_on = 0;
		Hide(1);
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_LAP_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->HideObject(object, true);
	}

	void HUDObject_Position::StartNewLap(unsigned int lap)
	{
		if (m_on == 0)
		{
			return;
		}

		switch (lap)
		{
		case 1:
		{
			const unsigned int rotateGroup = g_HUDObjectNames[HUD::HUD_OBJ_ROTATE_GROUP].m_hashes[m_viewColumn];
			SceneManager* const keyScenes = ToolSceneManager();
			keyScenes->SetToKeyframe(rotateGroup, HASH_ROTATE_START, false);
			const unsigned int segmentGroup3 = g_HUDObjectNames[HUD::HUD_OBJ_SEGMENT_GROUP_3].m_hashes[m_viewColumn];
			SceneManager* const keyScenes2 = ToolSceneManager();
			keyScenes2->SetToKeyframe(segmentGroup3, kKeyframe_LapStart, true);
			break;
		}
		case 2:
		{
			const unsigned int rotateGroup = g_HUDObjectNames[HUD::HUD_OBJ_ROTATE_GROUP].m_hashes[m_viewColumn];
			SceneManager* const playScenes = ToolSceneManager();
			playScenes->PlayObjectAnimByHash(rotateGroup, HASH_ROTATE_START, HASH_ROTATE_END, PLAYBACK_LINEAR, false);
			const unsigned int segmentGroup1 = g_HUDObjectNames[HUD::HUD_OBJ_SEGMENT_GROUP_1].m_hashes[m_viewColumn];
			SceneManager* const keyScenes3 = ToolSceneManager();
			keyScenes3->SetToKeyframe(segmentGroup1, kKeyframe_LapEnd, true);
			break;
		}
		case 3:
		{
			const unsigned int rotateGroup = g_HUDObjectNames[HUD::HUD_OBJ_ROTATE_GROUP].m_hashes[m_viewColumn];
			SceneManager* const playScenes2 = ToolSceneManager();
			playScenes2->PlayObjectAnimByHash(rotateGroup, HASH_ROTATE_START_2, HASH_ROTATE_END_2, PLAYBACK_LINEAR, false);
			const unsigned int segmentGroup1 = g_HUDObjectNames[HUD::HUD_OBJ_SEGMENT_GROUP_1].m_hashes[m_viewColumn];
			SceneManager* const keyScenes4 = ToolSceneManager();
			keyScenes4->SetToKeyframe(segmentGroup1, kKeyframe_LapEnd, true);
			const unsigned int segmentGroup3 = g_HUDObjectNames[HUD::HUD_OBJ_SEGMENT_GROUP_3].m_hashes[m_viewColumn];
			SceneManager* const keyScenes5 = ToolSceneManager();
			keyScenes5->SetToKeyframe(segmentGroup3, kKeyframe_LapEnd, true);
			return;
		}
		default:
			return;
		}
		const unsigned int segmentGroup2 = g_HUDObjectNames[HUD::HUD_OBJ_SEGMENT_GROUP_2].m_hashes[m_viewColumn];
		SceneManager* const keyScenes6 = ToolSceneManager();
		keyScenes6->SetToKeyframe(segmentGroup2, kKeyframe_LapStart, true);
	}

	void HUDObject_Position::SetLapProgress(unsigned int lap, float progress)
	{
		if (m_on == 0)
		{
			return;
		}

		unsigned int object = 0;
		bool known = true;
		switch (lap)
		{
		case 1:
			object = g_HUDObjectNames[HUD::HUD_OBJ_SEGMENT_GROUP_1].m_hashes[m_viewColumn];
			break;
		case 2:
			object = g_HUDObjectNames[HUD::HUD_OBJ_SEGMENT_GROUP_3].m_hashes[m_viewColumn];
			break;
		case 3:
			object = g_HUDObjectNames[HUD::HUD_OBJ_SEGMENT_GROUP_2].m_hashes[m_viewColumn];
			break;
		default:
			known = false;
			break;
		}

		if (known)
		{
			ToolSceneManager()->SetObjectKeyframeByHash(object, kKeyframe_LapStart, kKeyframe_LapEnd, progress, true);
		}
		sprintf_s(m_lapString.m_pBuffer, m_lapString.m_uSize, "%d", lap);
	}

	void HUDObject_Position::SetPositionString(CSizedStringGen& string, HUD::ObjectID row, unsigned int position) const
	{
		sprintf_s(string.m_pBuffer, string.m_uSize, "%d", position);

		// the suffix: "st", "nd", "rd" or none
		switch (position)
		{
		case 1:
		{
			const unsigned int object = g_HUDObjectNames[static_cast<unsigned int>(row)].m_hashes[m_viewColumn];
			SceneManager* const textScenes = ToolSceneManager();
			textScenes->ChangeTextObjectString(object, HASH_POS_ST);
			break;
		}
		case 2:
		{
			const unsigned int object = g_HUDObjectNames[static_cast<unsigned int>(row)].m_hashes[m_viewColumn];
			SceneManager* const textScenes2 = ToolSceneManager();
			textScenes2->ChangeTextObjectString(object, HASH_POS_ND);
			break;
		}
		case 3:
		{
			const unsigned int object = g_HUDObjectNames[static_cast<unsigned int>(row)].m_hashes[m_viewColumn];
			SceneManager* const textScenes3 = ToolSceneManager();
			textScenes3->ChangeTextObjectString(object, HASH_POS_RD);
			break;
		}
		default:
		{
			const unsigned int object = g_HUDObjectNames[static_cast<unsigned int>(row)].m_hashes[m_viewColumn];
			SceneManager* const textScenes4 = ToolSceneManager();
			textScenes4->ChangeTextObjectString(object, HASH_POS_TH);
			break;
		}
		}
	}

	void HUDObject_Position::SetPosition(unsigned int position)
	{
		if (m_on == 0)
		{
			return;
		}

		bool firstOfRace = false;
		if (m_bShown != 0 && RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
		{
			m_bShown = 0;
			firstOfRace = true;
			if (Network_IsNetworkGame())
			{
				m_uPosition = 0;
			}
		}

		if (m_uPosition == 0)
		{
			SetPositionString(m_positionString, HUD::HUD_OBJ_POS_TITLE_TEXT_1, position);
			m_uPosition = position;
			return;
		}

		const unsigned int middle = g_HUDObjectNames[HUD::HUD_OBJ_MIDDLE].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectLockState(middle, true);
		const unsigned int end = g_HUDObjectNames[HUD::HUD_OBJ_END].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectLockState(end, true);
		const unsigned int rotateGroup = g_HUDObjectNames[HUD::HUD_OBJ_ROTATE_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectLockState(rotateGroup, true);

		const unsigned int ownObject = g_HUDObjectNames[m_eObjectID].m_hashes[m_viewColumn];

		if (position < m_uPosition)
		{
			ToolSceneManager()->PlayObjectAnimByHash(ownObject, HUDHash_ANIM_START, HUDHash_ANIM_END, PLAYBACK_LINEAR, true);
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_LAP_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(object, kAnim_SlideUpFrom, kAnim_SlideUpTo, PLAYBACK_LINEAR, true);
			SetPositionString(m_positionString, HUD::HUD_OBJ_POS_TITLE_TEXT_1, m_uPosition);
			SetPositionString(m_previousString, HUD::HUD_OBJ_POS_TITLE_TEXT_2, position);

			if (position < static_cast<unsigned int>(kGoodPositions))
			{
				const unsigned int posText1 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TEXT_1].m_hashes[m_viewColumn];
				ToolSceneManager()->SetToKeyframe(posText1, kKeyframe_Good, true);
				const unsigned int posTitleText1 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TITLE_TEXT_1].m_hashes[m_viewColumn];
				ToolSceneManager()->SetToKeyframe(posTitleText1, kKeyframe_Good, true);
			}
			else
			{
				const unsigned int posText1 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TEXT_1].m_hashes[m_viewColumn];
				ToolSceneManager()->SetToKeyframe(posText1, HASH_MULTI_POS, true);
				const unsigned int posTitleText1 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TITLE_TEXT_1].m_hashes[m_viewColumn];
				ToolSceneManager()->SetToKeyframe(posTitleText1, HASH_MULTI_POS, true);
			}
		}
		else if (m_uPosition < position)
		{
			ToolSceneManager()->PlayObjectAnimByHash(ownObject, HUDHash_ANIM_END, HUDHash_ANIM_START, PLAYBACK_LINEAR, true);
			const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_LAP_GROUP].m_hashes[m_viewColumn];
			ToolSceneManager()->PlayObjectAnimByHash(object, kAnim_SlideUpTo, kAnim_SlideUpFrom, PLAYBACK_LINEAR, true);
			if (position == static_cast<unsigned int>(kWorstPosition))
			{
				firstOfRace = true;
			}
			SetPositionString(m_positionString, HUD::HUD_OBJ_POS_TITLE_TEXT_1, position);
			SetPositionString(m_previousString, HUD::HUD_OBJ_POS_TITLE_TEXT_2, m_uPosition);
		}

		if (position == static_cast<unsigned int>(kWorstPosition) && firstOfRace)
		{
			const unsigned int posText1 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TEXT_1].m_hashes[m_viewColumn];
			ToolSceneManager()->SetToKeyframe(posText1, HASH_MULTI_POS, true);
			const unsigned int posTitleText1 = g_HUDObjectNames[HUD::HUD_OBJ_POS_TITLE_TEXT_1].m_hashes[m_viewColumn];
			ToolSceneManager()->SetToKeyframe(posTitleText1, HASH_MULTI_POS, true);
		}

		const unsigned int middle2 = g_HUDObjectNames[HUD::HUD_OBJ_MIDDLE].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectLockState(middle2, false);
		const unsigned int end2 = g_HUDObjectNames[HUD::HUD_OBJ_END].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectLockState(end2, false);
		const unsigned int rotateGroup2 = g_HUDObjectNames[HUD::HUD_OBJ_ROTATE_GROUP].m_hashes[m_viewColumn];
		ToolSceneManager()->SetObjectLockState(rotateGroup2, false);
		m_uPosition = position;
	}
}
