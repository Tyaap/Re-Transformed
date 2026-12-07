// The SE_RTTI registrations of CameoObjectManager.cpp.

#include "Libraries/Race/Source/CameoObjectManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI CameoObjectManager::m_SE_RTTI("CameoObjectManager", &SeManagerBase::m_SE_RTTI, "CameoObjectManager", reinterpret_cast<SeManagerBase**>(&CameoObjectManager::ms_pSE_RTTI_SINGLETON), 0xD8, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<CameoObjectManager>, &SePlacementNew<CameoObjectManager>, &RttiSlRegisterHandler<CameoObjectManager>, &RttiOnCreateObjectFromFile<CameoObjectManager>);  // 0x00EB0198
