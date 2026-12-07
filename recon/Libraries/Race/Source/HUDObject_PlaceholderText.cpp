// note      (the rest of the earlier list, now written:)
// PlaceholderText and Tutorial constructors and destructors, PlaceholderText::Update (calls the unnamed helpers), and
// HUDObject_Tutorial::Update is in another file.
// A CSizedStringGen formats its buffer (with its capacity) with "%s". HUDQueuedText is a ring of eight 0x2C byte entries
// {capacity, buffer, time, state, timer, ... callback and its argument}, a count and the write index; Reset empties every
// entry's buffer and clears its time and callback. The tutorial HUD object has two text pieces of 0x18 bytes (row, sized
// string, capacity, buffer).
// kEntry* and kPiece* are descriptive.
#include "CSizedStringGen.inl"
#include "CSizedStringGen.h"

#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "World.h"
#include "HUDObject_PlaceholderText.h"
#include "HUDObject_Tutorial.h"
#include "HUDQueuedText.h"
#include "Libraries/Race/Source/RacingGame/HUDQueuedTextCallback.h"
#include "HUDQueuedTextItem.h"
#include "HUDObjectNames.h"
#include <stdio.h>
#include <string.h>
#include "ToolSceneManager.h"
#include "HUDObject.h"
#include <math.h>
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CStringGenerator.h"

#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "HUDTutorialString.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/HUDInstance.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kEntryCount = 8;

	const unsigned int kPieces = 2;

	const unsigned int kKeyframe_Hidden = HUDHash_OFF;
}

void CSizedStringGen::GenerateString(unsigned char* output)
{
	sprintf_s(reinterpret_cast<char*>(output), m_uSize, "%s", m_pBuffer);
}

void HUD::HUDQueuedText::Reset()
{
	for (unsigned int i = 0; i < kEntryCount; ++i)
	{
		m_items[i].m_time = 0.0f;
		m_items[i].m_text.m_pBuffer[0] = 0;
		m_items[i].m_callback = 0;
		m_items[i].m_data = 0;
	}
	m_items[7].m_callback = 0;
	m_items[7].m_data = 0;
	m_readIndex = 0;
	m_writeIndex = 0;
}

void HUD::HUDObject_PlaceholderText::Reset()
{
	HUDObject::Reset();
	m_queue.Reset();
	const unsigned int infoText = g_HUDObjectNames[HUD::HUD_OBJ_INFO_TEXT].m_hashes[m_viewColumn];
	SceneManager* const keyScenes = ToolSceneManager();
	keyScenes->SetToKeyframe(infoText, HUDHash_ANIM_OFF_END, true);
}

void HUD::HUDObject_Tutorial::Reset()
{
	HUDObject::Reset();

	for (unsigned int i = 0; i < kPieces; ++i)
	{
		HUD::HUDTutorialString& string = m_strings[i];
		sprintf_s(string.m_text.m_pBuffer, string.m_text.m_uSize, "");

		const unsigned int object = g_HUDObjectNames[string.m_row].m_hashes[m_viewColumn];
		ToolSceneManager()->ChangeTextObjectString(object, &string.m_text);
	}

	const unsigned int missionPopUpBox = g_HUDObjectNames[HUD::HUD_OBJ_MISSION_POP_UP_BOX].m_hashes[m_viewColumn];
	SceneManager* const keyScenes = ToolSceneManager();
	keyScenes->SetToKeyframe(missionPopUpBox, kKeyframe_Hidden, true);
}

void HUD::HUDObject_Tutorial::SetString(unsigned int index, const char* text)
{
	if (m_on == 0 || index >= kPieces)
	{
		return;
	}

	sprintf_s(m_strings[index].m_text.m_pBuffer, m_strings[index].m_text.m_uSize, text);

	const unsigned int object = g_HUDObjectNames[m_strings[index].m_row].m_hashes[m_viewColumn];
	ToolSceneManager()->ChangeTextObjectString(object, &m_strings[index].m_text);
}

void HUD::HUDObject_Tutorial::ShowString(unsigned int index)
{
	if (m_on == 0 || index >= kPieces)
	{
		return;
	}

	const unsigned int missionPopUpBox = g_HUDObjectNames[HUD::HUD_OBJ_MISSION_POP_UP_BOX].m_hashes[m_viewColumn];
	ToolSceneManager()->ShowObject(missionPopUpBox, true);
	const unsigned int text1 = g_HUDObjectNames[HUD::HUD_OBJ_TEXT_1].m_hashes[m_viewColumn];
	ToolSceneManager()->ShowObject(text1, true);
	const unsigned int missionPopUpBox2 = g_HUDObjectNames[HUD::HUD_OBJ_MISSION_POP_UP_BOX].m_hashes[m_viewColumn];
	ToolSceneManager()->PlayObjectAnimByHash(missionPopUpBox2, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
}

void HUD::HUDObject_Tutorial::HideString(unsigned int index)
{
	if (m_on == 0 || index >= kPieces)
	{
		return;
	}

	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(g_HUDObjectNames[HUD::HUD_OBJ_MISSION_POP_UP_BOX].m_hashes[m_viewColumn], HUDHash_ANIM_ON_END, HUDHash_ANIM_ON_START, PLAYBACK_LINEAR, true);
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(g_HUDObjectNames[HUD::HUD_OBJ_MISSON_POP_UP_ICON].m_hashes[m_viewColumn], true);
}
// The queue's items: a 0x80 byte text and its show time, state, animation value and target and
// the optional callback with its argument.
HUD::HUDQueuedTextItem::HUDQueuedTextItem()
	: m_text(0x80)
{
	m_time = 0.0f;
	m_value = 0.0f;
	m_target = 0.0f;
	m_state = kState_Idle;
	m_callback = 0;
	m_data = 0;
}

HUD::HUDQueuedTextItem::~HUDQueuedTextItem()
{
}

HUD::HUDQueuedText::HUDQueuedText()
{
}

HUD::HUDQueuedText::~HUDQueuedText()
{
}

// the next item to show (the read index wraps after eight)
void HUD::HUDQueuedText::NextItem()
{
	++m_readIndex;
	if (m_readIndex >= kEntryCount)
	{
		m_readIndex = 0;
	}
}

// adds a text at the write index unless that item is still in use
void HUD::HUDQueuedText::QueueString(const char* text, float time, HUD::HUDQueuedTextCallback* callback, unsigned int data)
{
	if (text == 0 || m_items[m_writeIndex].m_state != HUD::HUDQueuedTextItem::kState_Idle)
	{
		return;
	}
	m_items[m_writeIndex].m_time = time;
	strcpy_s(m_items[m_writeIndex].m_text.m_pBuffer, m_items[m_writeIndex].m_text.m_uSize, text);
	m_items[m_writeIndex].m_state = HUD::HUDQueuedTextItem::kState_New;
	m_items[m_writeIndex].m_callback = callback;
	m_items[m_writeIndex].m_data = data;
	m_writeIndex += 1;
	if (m_writeIndex == kEntryCount)
	{
		m_writeIndex = 0;
	}
}

void HUD::HUDObject_PlaceholderText::QueuePopupString(const char* text, float time, HUD::HUDQueuedTextCallback* callback, unsigned int data)
{
	m_queue.QueueString(text, time, callback, data);
}

void HUD::HUDObject_PlaceholderText::Update(float dt)
{
	if (m_on == 0)
	{
		return;
	}
	HUD::HUDObject::Update(dt);
	int left = 0x14;
	int right = -0x7D;
	int far = -0x18C;
	const unsigned int players = RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse;
	if (players == 2)
	{
		right = -0x87;
		far = -0x22C;
	}
	else if (players > 2)
	{
		left = -200;
		right = -400;
		far = -0x2F8;
	}
	HUD::HUDQueuedTextItem& item = m_queue.m_items[m_queue.m_readIndex];
	int& state = item.m_state;
	float& position = item.m_value;
	float& target = item.m_target;
	if (state == HUD::HUDQueuedTextItem::kState_Idle)
	{
		return;
	}
	if (item.m_callback != 0)
	{
		item.m_callback->OnShow(item.m_time, item.m_text, item.m_data);
	}
	if (state == HUD::HUDQueuedTextItem::kState_New)
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(g_HUDObjectNames[HUD::HUD_OBJ_POP_UP_INFO_TEXT].m_hashes[m_viewColumn], &item.m_text);
		float start = static_cast<float>(far - left) != 0.0f ? static_cast<float>(right - left) / static_cast<float>(far - left) : 0.0f;
		start = fabsf(start);
		const int width = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetStringPixelWidth(g_HUDObjectNames[HUD::HUD_OBJ_POP_UP_INFO_TEXT].m_hashes[m_viewColumn]);
		float fraction = static_cast<float>(static_cast<unsigned int>(width));
		fraction = fraction != 0.0f ? fraction / fabsf(static_cast<float>(far - right)) : 0.0f;
		if (fraction < 0.0f)
		{
			fraction = 0.0f;
		}
		else if (1.0f < fraction)
		{
			fraction = 1.0f;
		}
		state = HUD::HUDQueuedTextItem::kState_In;
		target = (1.0f - fraction) * start + fraction;
		position = 0.0f;
		return;
	}
	if (state == HUD::HUDQueuedTextItem::kState_In)
	{
		position = dt * 4.0f + position;
		if (target <= position)
		{
			state = HUD::HUDQueuedTextItem::kState_Shown;
			position = target;
		}
		HUD_SetObjectKeyframe(m_viewColumn, HUD::HUD_OBJ_INFO_TEXT, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, position);
		return;
	}
	if (state == HUD::HUDQueuedTextItem::kState_Shown)
	{
		float& time = item.m_time;
		const float previous = time;
		time = previous - dt;
		if (previous - dt <= 0.0f)
		{
			target = 0.0f;
			state = HUD::HUDQueuedTextItem::kState_Out;
		}
		return;
	}
	if (state == HUD::HUDQueuedTextItem::kState_Out)
	{
		position = position - dt * 4.0f;
		if (position <= target)
		{
			position = target;
			state = HUD::HUDQueuedTextItem::kState_Idle;
			item.m_time = 0.0f;
			item.m_callback = 0;
			m_queue.NextItem();
		}
		HUD_SetObjectKeyframe(m_viewColumn, HUD::HUD_OBJ_INFO_TEXT, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, position);
	}
}

HUD::HUDObject_PlaceholderText::~HUDObject_PlaceholderText()
{
}

HUD::HUDObject_Tutorial::~HUDObject_Tutorial()
{
}

HUD::HUDObject_PlaceholderText::HUDObject_PlaceholderText(unsigned int viewport)
	: HUDObject("PlaceholderText", viewport, HUD::HUD_OBJ_INFO_TEXT, HUDHash_None, HUDHash_None, HUDHash_None, HUDHash_None)
{
}

HUD::HUDObject_Tutorial::HUDObject_Tutorial(unsigned int viewport)
	: HUDObject("HUDObject_Tutorial", viewport, HUD::HUD_OBJ_MISSION_POP_UP_BOX, HUDHash_None, HUDHash_None, HUDHash_None, HUDHash_None)
{
	m_strings[0].m_row = 0xDC;
	m_strings[1].m_row = 0xDD;
}

// a text row of the tutorial: 128 bytes of text
HUD::HUDTutorialString::HUDTutorialString()
	: m_row(0x229),
	m_text(0x80)
{
}

HUD::HUDTutorialString::~HUDTutorialString()
{
}

// 0x007168C0 folded into HUD::HUDObject_GMChao::Update on PC (identical code)
void HUD::HUDObject_Tutorial::Update(float deltaTime)
{
	if (m_on != 0)
	{
		HUDObject::Update(deltaTime);
	}
}

void* SumoTool_AllocUnaligned(unsigned int size)
{
	return SumoToolGlobalMalloc(size, 1, 0, 0);
}
