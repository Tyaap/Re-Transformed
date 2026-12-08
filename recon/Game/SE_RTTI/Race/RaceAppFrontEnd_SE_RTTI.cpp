// The SE_RTTI registrations of RaceAppFrontEnd.cpp.

#include "Libraries/Race/Source/RaceAppFrontEnd.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI RaceApp_FrontEndManager::m_SE_RTTI("RaceApp_FrontEndManager", &SeManagerBase::m_SE_RTTI, "RaceApp_FrontEndManager", reinterpret_cast<SeManagerBase**>(&RaceApp_FrontEndManager::ms_pSE_RTTI_SINGLETON), sizeof(RaceApp_FrontEndManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<RaceApp_FrontEndManager>, &SePlacementNew<RaceApp_FrontEndManager>, &RttiSlRegisterHandler<RaceApp_FrontEndManager>, &RttiOnCreateObjectFromFile<RaceApp_FrontEndManager>);  // 0x00E9F8C8
