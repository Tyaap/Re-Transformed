// Two queued text displays. Each shows the current item of its HUDQueuedText; an item goes
// through the states 1 (new), 2 (coming in), 4 (shown for its time), 3 (going out) and back to 0,
// when the queue moves on to the next item.
// - The scoring move text (row 0xF5) slides a bar in to a keyframe that depends on the text's
//   pixel width, relative to the space between the screen positions for one / two viewports or
//   more (the camera manager's viewport count), at four keyframe units a second, and plays the
//   "Play_Global_Message_Alert" sound.
// - The super snazzy text (row 0x148) writes the text to three scene objects and plays the show
//   and hide animations; an item's callback may change its text and time every frame.
//
// The g_HUD* table names, the k* constants and the state
// names are descriptive.
#include "CSizedStringGen.inl"
#include "CSizedStringGen.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "World.h"
#include "HUDObject_ScoringMoveText.h"
#include "HUDObject_SuperSnazzyText.h"
#include "HUDQueuedText.h"
#include "Libraries/Race/Source/RacingGame/HUDQueuedTextCallback.h"
#include "HUDQueuedTextItem.h"
#include "HUDObjectNames.h"
#include <math.h>
#include "ToolSceneManager.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/HUDInstance.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kKeyframe_SnazzyHidden = HUDHash_OFF;
}

int HUD_IsObjectAnimFinished(unsigned int viewport, unsigned int object)
{
	const unsigned int hash = g_HUDObjectNames[object].m_hashes[viewport];
	return ToolSceneManager()->IsObjectAnimFinished(hash);
}

namespace HUD
{
	HUDObject_SuperSnazzyText::HUDObject_SuperSnazzyText(unsigned int index)
		: HUDObject("HUDObject_SuperSnazzyText", index, HUD::HUD_OBJ_STAR_MAIN_TEXT_GROUP,
			HUDHash_None, HUDHash_None,
			HUDHash_None, HUDHash_None)
	{
	}

	HUDObject_SuperSnazzyText::~HUDObject_SuperSnazzyText()
	{
	}

	void HUDObject_SuperSnazzyText::QueueString(const char* text, float time, HUDQueuedTextCallback* callback, unsigned int data)
	{
		if (m_on != 0)
		{
			m_queue.QueueString(text, time, callback, data);
		}
	}

	void HUDObject_SuperSnazzyText::Reset()
	{
		HUDObject::Reset();
		m_queue.Reset();
		const unsigned int object = g_HUDObjectNames[HUD::HUD_OBJ_STAR_MAIN_TEXT_GROUP].m_hashes[m_viewColumn];
		SceneManager* const keyScenes = ToolSceneManager();
		keyScenes->SetToKeyframe(object, kKeyframe_SnazzyHidden, true);
	}

	void HUDObject_SuperSnazzyText::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);
		HUDQueuedTextItem& item = m_queue.m_items[m_queue.m_readIndex];
		if (item.m_state == HUD::HUDQueuedTextItem::kState_Idle)
		{
			return;
		}
		if (item.m_callback != 0)
		{
			item.m_callback->OnShow(item.m_time, item.m_text, item.m_data);
		}
		const int state = item.m_state;
		if (state == HUD::HUDQueuedTextItem::kState_New)
		{
			const unsigned int textA = g_HUDObjectNames[HUD::HUD_OBJ_STAR_MAIN_TEXT_1].m_hashes[m_viewColumn];
			ToolSceneManager()->ChangeTextObjectString(textA, &item.m_text);
			const unsigned int textB = g_HUDObjectNames[HUD::HUD_OBJ_STAR_MAIN_TEXT_2].m_hashes[m_viewColumn];
			ToolSceneManager()->ChangeTextObjectString(textB, &item.m_text);
			const unsigned int textC = g_HUDObjectNames[HUD::HUD_OBJ_STAR_MAIN_TEXT_3].m_hashes[m_viewColumn];
			ToolSceneManager()->ChangeTextObjectString(textC, &item.m_text);
			ToolSceneManager()->ShowObject(g_HUDObjectNames[HUD::HUD_OBJ_STAR_MAIN_TEXT_GROUP].m_hashes[m_viewColumn], true);
			ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_STAR_MAIN_TEXT_GROUP].m_hashes[m_viewColumn], HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
			item.m_state = HUD::HUDQueuedTextItem::kState_In;
		}
		else if (state == HUD::HUDQueuedTextItem::kState_In)
		{
			item.m_time = item.m_time - deltaTime;
			const unsigned int main = g_HUDObjectNames[HUD::HUD_OBJ_STAR_MAIN_TEXT_GROUP].m_hashes[m_viewColumn];
			if (ToolSceneManager()->IsObjectAnimFinished(main) != 0)
			{
				item.m_state = HUD::HUDQueuedTextItem::kState_Shown;
			}
		}
		else if (state == HUD::HUDQueuedTextItem::kState_Shown)
		{
			const float time = item.m_time;
			item.m_time = time - deltaTime;
			if (time - deltaTime <= 0.0f)
			{
				ToolSceneManager()->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_STAR_MAIN_TEXT_GROUP].m_hashes[m_viewColumn], HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
				item.m_state = HUD::HUDQueuedTextItem::kState_Out;
			}
		}
		else if (state == HUD::HUDQueuedTextItem::kState_Out && HUD_IsObjectAnimFinished(m_viewColumn, HUD::HUD_OBJ_STAR_MAIN_TEXT_GROUP))
		{
			item.m_time = 0.0f;
			item.m_state = HUD::HUDQueuedTextItem::kState_Idle;
			m_queue.NextItem();
		}
	}

	HUDObject_ScoringMoveText::HUDObject_ScoringMoveText(unsigned int index)
		: HUDObject("HUDObject_ScoringMoveText", index, HUD::HUD_OBJ_SCORING_MOVE,
			HUDHash_None, HUDHash_None,
			HUDHash_None, HUDHash_None)
	{
		const unsigned int scoringGroupMain = g_HUDObjectNames[HUD::HUD_OBJ_SCORING_GROUP_MAIN].m_hashes[m_viewColumn];
		ToolSceneManager()->ShowObject(scoringGroupMain, true);
		m_alertSound = static_cast<unsigned int>(SlAudio_Wwise::GetIDFromString("Play_Global_Message_Alert"));
	}

	HUDObject_ScoringMoveText::~HUDObject_ScoringMoveText()
	{
	}

	void HUDObject_ScoringMoveText::Reset()
	{
		HUDObject::Reset();
		m_queue.Reset();
		const unsigned int bar = g_HUDObjectNames[HUD::HUD_OBJ_SCORING_MOVE].m_hashes[m_viewColumn];
		SceneManager* const keyScenes2 = ToolSceneManager();
		keyScenes2->SetToKeyframe(bar, HUDHash_ANIM_OFF_END, true);
	}

	void HUDObject_ScoringMoveText::Update(float deltaTime)
	{
		if (m_on == 0)
		{
			return;
		}
		HUDObject::Update(deltaTime);
		const unsigned int viewports = RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse;
		const bool many = 2 < viewports;
		const int left = many ? -0xC8 : 0x14;
		const int textLeft = many ? -0x190 : -0x7D;
		const int right = many ? -0x26C : -0x18C;
		HUDQueuedTextItem& item = m_queue.m_items[m_queue.m_readIndex];
		const int state = item.m_state;
		if (state == HUD::HUDQueuedTextItem::kState_New)
		{
			const unsigned int text = g_HUDObjectNames[HUD::HUD_OBJ_SCORING_MOVE_TEXT].m_hashes[m_viewColumn];
			ToolSceneManager()->ChangeTextObjectString(text, &item.m_text);
			float start = static_cast<float>(right - left);
			if (start == 0.0f)
			{
				start = 0.0f;
			}
			else
			{
				start = static_cast<float>(textLeft - left) / start;
			}
			const unsigned int widthObject = g_HUDObjectNames[HUD::HUD_OBJ_SCORING_MOVE_TEXT].m_hashes[m_viewColumn];
			const unsigned int width = static_cast<unsigned int>(ToolSceneManager()->GetStringPixelWidth(widthObject));
			float fraction = static_cast<float>(width);
			if (fraction == 0.0f)
			{
				fraction = 0.0f;
			}
			else
			{
				fraction = fraction / fabsf(static_cast<float>(right - textLeft));
			}
			if (!(fraction < 0.0f))
			{
				if (fraction > 1.0f)
				{
					fraction = 1.0f;
				}
			}
			else
			{
				fraction = 0.0f;
			}
			item.m_state = HUD::HUDQueuedTextItem::kState_In;
			item.m_target = (1.0f - fraction) * fabsf(start) + fraction;
			item.m_value = 0.0f;
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(m_alertSound, 0, 0);
			return;
		}
		if (state == HUD::HUDQueuedTextItem::kState_In)
		{
			const float value = deltaTime * 4.0f + item.m_value;
			item.m_value = value;
			if (item.m_target <= value)
			{
				item.m_state = HUD::HUDQueuedTextItem::kState_Shown;
				item.m_value = item.m_target;
			}
			const float keyframe = item.m_value;
			const unsigned int bar = g_HUDObjectNames[HUD::HUD_OBJ_SCORING_MOVE].m_hashes[m_viewColumn];
			ToolSceneManager()->SetObjectKeyframeByHash(bar, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, keyframe, true);
			return;
		}
		if (state == HUD::HUDQueuedTextItem::kState_Shown)
		{
			const float time = item.m_time;
			item.m_time = time - deltaTime;
			if (time - deltaTime <= 0.0f)
			{
				item.m_target = 0.0f;
				item.m_state = HUD::HUDQueuedTextItem::kState_Out;
			}
		}
		else if (state == HUD::HUDQueuedTextItem::kState_Out)
		{
			const float value = item.m_value - deltaTime * 4.0f;
			item.m_value = value;
			if (value <= item.m_target)
			{
				item.m_state = HUD::HUDQueuedTextItem::kState_Idle;
				item.m_value = item.m_target;
				item.m_time = 0.0f;
				m_queue.NextItem();
			}
			HUD_SetObjectKeyframe(m_viewColumn, HUD::HUD_OBJ_SCORING_MOVE, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, item.m_value);
		}
	}

	void HUDObject_ScoringMoveText::QueueMove(const char* text, float value)
	{
		if (m_on != 0 && text != 0)
		{
			m_queue.QueueString(text, value, 0, 0);
		}
	}
}
