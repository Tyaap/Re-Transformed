// The SE_RTTI registrations of RaceNetworkManager.cpp.

#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI RaceNetworkManager::m_SE_RTTI("RaceNetworkManager", &SeManagerBase::m_SE_RTTI, "RaceNetworkManager", reinterpret_cast<SeManagerBase**>(&RaceNetworkManager::ms_pSE_RTTI_SINGLETON), sizeof(RaceNetworkManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<RaceNetworkManager>, &SePlacementNew<RaceNetworkManager>, &RttiSlRegisterHandler<RaceNetworkManager>, &RttiOnCreateObjectFromFile<RaceNetworkManager>);  // 0x00EA37B0
