// The SE_RTTI registrations of SeRamp.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeUtils/Common/SeDefinitionRampNode.h"
#include "SeUtils/Common/SeRamp.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeUtilsManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

SE_RTTI SeDefinitionRampNode::m_SE_RTTI("SeDefinitionRampNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionRampNode", reinterpret_cast<SeManagerBase**>(&SeUtilsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionRampNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionRampNode>, &SePlacementNew<SeDefinitionRampNode>, &RttiSlRegisterHandler<SeDefinitionRampNode>, &RttiOnCreateObjectFromFile<SeDefinitionRampNode>);  // 0x00EB1498
SE_RTTI SeDefinitionRampNodeVector4::m_SE_RTTI("SeDefinitionRampNodeVector4", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionRampNodeVector4", reinterpret_cast<SeManagerBase**>(&SeUtilsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionRampNodeVector4), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionRampNodeVector4>, &SePlacementNew<SeDefinitionRampNodeVector4>, &RttiSlRegisterHandler<SeDefinitionRampNodeVector4>, &RttiOnCreateObjectFromFile<SeDefinitionRampNodeVector4>);  // 0x00E9DEA8
