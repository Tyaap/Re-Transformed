// The SE_RTTI registrations of GameManager.cpp.

#include "Libraries/Race/Source/GameManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI GameManager::m_SE_RTTI("GameManager", &SeManagerBase::m_SE_RTTI, "GameManager", reinterpret_cast<SeManagerBase**>(&GameManager::ms_pSE_RTTI_SINGLETON), 0x1E90, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<GameManager>, &SePlacementNew<GameManager>, &RttiSlRegisterHandler<GameManager>, &RttiOnCreateObjectFromFile<GameManager>);  // 0x00EA7EF8
