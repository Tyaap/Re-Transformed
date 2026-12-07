// The SE_RTTI registrations of SeRuntimePrims.cpp.

#include "SeRender/Common/SePrimManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SePrimManager::m_SE_RTTI("SePrimManager", &SeManagerBase::m_SE_RTTI, "SePrimManager", reinterpret_cast<SeManagerBase**>(&SePrimManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SePrimManager>, &SePlacementNew<SePrimManager>, &RttiSlRegisterHandler<SePrimManager>, &RttiOnCreateObjectFromFile<SePrimManager>);  // 0x00EAB598
