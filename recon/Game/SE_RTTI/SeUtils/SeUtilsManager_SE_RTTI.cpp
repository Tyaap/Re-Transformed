// The SE_RTTI registrations of SeUtilsManager.cpp.

#include "SeUtils/Common/SeUtilsManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeUtilsManager::m_SE_RTTI("SeUtilsManager", &SeManagerBase::m_SE_RTTI, "SeUtilsManager", reinterpret_cast<SeManagerBase**>(&SeUtilsManager::ms_pSE_RTTI_SINGLETON), 0xF0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeUtilsManager>, &SePlacementNew<SeUtilsManager>, &RttiSlRegisterHandler<SeUtilsManager>, &RttiOnCreateObjectFromFile<SeUtilsManager>);  // 0x00EBD528
