// The SE_RTTI registrations of DriftZoneMarkerManager.cpp.

#include "Libraries/Race/Source/DriftZoneMarkerManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI DriftZoneMarkerManager::m_SE_RTTI("DriftZoneMarkerManager", &SeManagerBase::m_SE_RTTI, "DriftZoneMarkerManager", reinterpret_cast<SeManagerBase**>(&DriftZoneMarkerManager::ms_pSE_RTTI_SINGLETON), sizeof(DriftZoneMarkerManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<DriftZoneMarkerManager>, &SePlacementNew<DriftZoneMarkerManager>, &RttiSlRegisterHandler<DriftZoneMarkerManager>, &RttiOnCreateObjectFromFile<DriftZoneMarkerManager>);  // 0x00EBE368
