// The SE_RTTI registrations of RaceNodeManager.cpp.

#include "Libraries/Race/Source/RaceNodeManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI RaceNodeManager::m_SE_RTTI("RaceNodeManager", &SeManagerBase::m_SE_RTTI, "RaceNodeManager", (&RaceNodeManager::ms_pSE_RTTI_SINGLETON), sizeof(RaceNodeManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<RaceNodeManager>, &SePlacementNew<RaceNodeManager>, &RttiSlRegisterHandler<RaceNodeManager>, &RttiOnCreateObjectFromFile<RaceNodeManager>);  // 0x00E9FFE8
