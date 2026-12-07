// The SE_RTTI registrations of SeResource.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeResource/Common/SeResource.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeResourceManager::m_SE_RTTI("SeResourceManager", &SeManagerBase::m_SE_RTTI, "SeResourceManager", reinterpret_cast<SeManagerBase**>(&SeResourceManager::ms_pSE_RTTI_SINGLETON), 0x13C, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeResourceManager>, &SePlacementNew<SeResourceManager>, &RttiSlRegisterHandler<SeResourceManager>, &RttiOnCreateObjectFromFile<SeResourceManager>);  // 0x00EB92A0
