// The SE_RTTI registrations of SeTimeLineManager.cpp.

#include "SeUtils/Common/SeTimeLineManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeTimeLineManager::m_SE_RTTI("SeTimeLineManager", &SeManagerBase::m_SE_RTTI, "SeTimeLineManager", reinterpret_cast<SeManagerBase**>(&SeTimeLineManager::ms_pSE_RTTI_SINGLETON), sizeof(SeTimeLineManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeTimeLineManager>, &SePlacementNew<SeTimeLineManager>, &RttiSlRegisterHandler<SeTimeLineManager>, &RttiOnCreateObjectFromFile<SeTimeLineManager>);  // 0x00EA6278
