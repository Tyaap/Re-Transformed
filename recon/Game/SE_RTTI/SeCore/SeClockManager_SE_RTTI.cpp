// The SE_RTTI registrations of SeClockManager.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeClockManager::m_SE_RTTI("SeClockManager", &SeManagerBase::m_SE_RTTI, "SeClockManager", reinterpret_cast<SeManagerBase**>(&SeClockManager::ms_pSE_RTTI_SINGLETON), sizeof(SeClockManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeClockManager>, &SePlacementNew<SeClockManager>, &RttiSlRegisterHandler<SeClockManager>, &RttiOnCreateObjectFromFile<SeClockManager>);  // 0x00EB6570
