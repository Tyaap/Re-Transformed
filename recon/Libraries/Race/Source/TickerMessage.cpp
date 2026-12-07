// The scrolling news ticker of the PC front end (see TickerMessage.h).
#include "CSizedStringGen.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "World.h"
#include "TickerMessage.h"
#include <string.h>
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void Ticker::stTickerObject::GetString(char* out)
{
	const unsigned int hash = m_hash;
	if (hash != 0 && hash != 0xFFFFFFFF)
	{
		const char* const text = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(Hash("TICKER_TEXT"), hash);
		if (text != 0)
		{
			strcpy_s(out, 0x100, text);
			return;
		}
		strcpy_s(out, 0x100, "(Unknown Hash)");
		return;
	}
	strcpy_s(out, 0x100, m_text.AsChar());
}

void Ticker::MessageManager::Clear()
{
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("TICKER_TEXT")))
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("TICKER_TEXT"));
	}
	m_queue.Clear();
}

Ticker::MessageManager::MessageManager()
	: m_queue(Ticker::stTickerObject(0))
{
	m_pGenerator = new CSizedStringGen(0x100);
}

Ticker::MessageManager::~MessageManager()
{
	Clear();
	if (m_pGenerator != 0)
	{
		delete m_pGenerator;
	}
}

unsigned int Ticker::MessageManager::AddMessage(const SlStringT<char>& text, float holdTime, unsigned int colour)
{
	return m_queue.Push(Ticker::stTickerObject(text, holdTime, SlColour<0, 1, 2, 3>(colour)));
}

void Ticker::MessageManager::Update(float dt)
{
	if (m_queue.m_uCount == 0)
	{
		return;
	}
	bool sceneReady = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("TICKER_TEXT")) != 0;
	if (!sceneReady)
	{
		const unsigned int renderList = RaceHandler::m_pWorld == 0 ? 0 : RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
		sceneReady = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash("TICKER_TEXT"), true, renderList) != 0;
	}
	Ticker::stTickerObject& record = m_queue.Front();
	switch (record.m_state)
	{
	case Ticker::stTickerObject::kState_Start:
	{
		char text[0x100];
		record.GetString(text);
		strcpy_s(m_pGenerator->m_pBuffer, 0x100, text);
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash("TICKER_TEXT\\MESSAGE_TEXT"), m_pGenerator);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("TICKER_TEXT\\TICKER"), Hash("SCROLL_ON_START"), Hash("SCROLL_ON_END"), PLAYBACK_LINEAR, true);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetOverrideType(Hash("TICKER_TEXT\\MESSAGE_TEXT"), OverrideType_Colour);
		CurrentKeyFrameState* const state = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetObjectState(Hash("TICKER_TEXT\\MESSAGE_TEXT"));
		if (state != 0)
		{
			state->m_alpha = record.m_colour.Alpha();
			state->m_red = record.m_colour.Red();
			state->m_green = record.m_colour.Green();
			state->m_blue = record.m_colour.Blue();
		}
		record.m_state = Ticker::stTickerObject::kState_ScrollOn;
		break;
	}
	case Ticker::stTickerObject::kState_ScrollOn:
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(Hash("TICKER_TEXT\\MESSAGE_TEXT")))
		{
			record.m_state = Ticker::stTickerObject::kState_Hold;
		}
		break;
	case Ticker::stTickerObject::kState_Hold:
	{
		const float held = dt + record.m_timer;
		record.m_timer = held;
		if (record.m_holdTime < held)
		{
			record.m_state = Ticker::stTickerObject::kState_ScrollOff;
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("TICKER_TEXT\\TICKER"), Hash("SCROLL_OFF_START"), Hash("SCROLL_OFF_END"), PLAYBACK_LINEAR, true);
		}
		break;
	}
	case Ticker::stTickerObject::kState_ScrollOff:
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(Hash("TICKER_TEXT\\MESSAGE_TEXT")))
		{
			record.m_state = Ticker::stTickerObject::kState_Done;
		}
		break;
	case Ticker::stTickerObject::kState_Done:
		m_queue.Pop();
		record.m_timer = record.m_holdTime;
		if (sceneReady)
		{
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("TICKER_TEXT"));
		}
		break;
	default:
		break;
	}
}
