// The SE_RTTI registrations of ST_EmSumoToolManager.cpp.

#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI EmSumoToolManager::m_SE_RTTI("EmSumoToolManager", &SeManagerBase::m_SE_RTTI, "EmSumoToolManager", reinterpret_cast<SeManagerBase**>(&EmSumoToolManager::ms_pSE_RTTI_SINGLETON), 0xE0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<EmSumoToolManager>, &SePlacementNew<EmSumoToolManager>, &RttiSlRegisterHandler<EmSumoToolManager>, &RttiOnCreateObjectFromFile<EmSumoToolManager>);  // 0x00E9CBA8
