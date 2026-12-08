// The SE_RTTI registrations of CameoObject.cpp.

#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/CameoObjectManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI CameoObjectDefinitionNode::m_SE_RTTI("CameoObjectDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "CameoObjectDefinitionNode", reinterpret_cast<SeManagerBase**>(&CameoObjectManager::ms_pSE_RTTI_SINGLETON), sizeof(CameoObjectDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<CameoObjectDefinitionNode>, &SePlacementNew<CameoObjectDefinitionNode>, &RttiSlRegisterHandler<CameoObjectDefinitionNode>, &RttiOnCreateObjectFromFile<CameoObjectDefinitionNode>);  // 0x00EA6BF8
SE_RTTI CameoObjectInstanceNode::m_SE_RTTI("CameoObjectInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "CameoObjectInstanceNode", reinterpret_cast<SeManagerBase**>(&CameoObjectManager::ms_pSE_RTTI_SINGLETON), sizeof(CameoObjectInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<CameoObjectInstanceNode>, &SePlacementNew<CameoObjectInstanceNode>, &RttiSlRegisterHandler<CameoObjectInstanceNode>, &RttiOnCreateObjectFromFile<CameoObjectInstanceNode>);  // 0x00E9C6E0
