// The SE_RTTI registrations of FrontEndmanager.cpp.

#include "Libraries/Race/Source/FrontEndManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI FrontEndManager::m_SE_RTTI("FrontEndManager", &SeManagerBase::m_SE_RTTI, "FrontEndManager", (&FrontEndManager::ms_pSE_RTTI_SINGLETON), 0x128, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<FrontEndManager>, &SePlacementNew<FrontEndManager>, &RttiSlRegisterHandler<FrontEndManager>, &RttiOnCreateObjectFromFile<FrontEndManager>);  // 0x00EB3AA0
