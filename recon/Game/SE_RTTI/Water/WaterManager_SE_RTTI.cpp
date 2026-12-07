// The SE_RTTI registrations of WaterManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI WaterManager::m_SE_RTTI("WaterManager", &SeManagerBase::m_SE_RTTI, "WaterManager", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), 0x150, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<WaterManager>, &SePlacementNew<WaterManager>, &RttiSlRegisterHandler<WaterManager>, &RttiOnCreateObjectFromFile<WaterManager>);  // 0x00EB48F0
