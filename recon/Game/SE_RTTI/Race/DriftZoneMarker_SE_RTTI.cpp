// The SE_RTTI registrations of DriftZoneMarker.cpp.

#include "Libraries/Race/Source/DriftZoneMarker.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Race/Source/DriftZoneMarkerManager.h"
#include "SeSceneGraph/Common/SeLocator.h"

SE_RTTI DriftZoneDefinitionNode::m_SE_RTTI("DriftZoneDefinitionNode", &SeDefinitionLocatorNode::m_SE_RTTI, "DriftZoneDefinitionNode", reinterpret_cast<SeManagerBase**>(&DriftZoneMarkerManager::ms_pSE_RTTI_SINGLETON), sizeof(DriftZoneDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<DriftZoneDefinitionNode>, &SePlacementNew<DriftZoneDefinitionNode>, &RttiSlRegisterHandler<DriftZoneDefinitionNode>, &RttiOnCreateObjectFromFile<DriftZoneDefinitionNode>);  // 0x00EB08B8
SE_RTTI DriftZoneInstanceNode::m_SE_RTTI("DriftZoneInstanceNode", &SeInstanceLocatorNode::m_SE_RTTI, "DriftZoneInstanceNode", reinterpret_cast<SeManagerBase**>(&DriftZoneMarkerManager::ms_pSE_RTTI_SINGLETON), sizeof(DriftZoneInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<DriftZoneInstanceNode>, &SePlacementNew<DriftZoneInstanceNode>, &RttiSlRegisterHandler<DriftZoneInstanceNode>, &RttiOnCreateObjectFromFile<DriftZoneInstanceNode>);  // 0x00EB2EB8
