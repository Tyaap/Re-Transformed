// The SE_RTTI registrations of SeDecal.cpp.

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeRender/Common/SeDecal.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeRender/Common/SeEntity.h"

SE_RTTI SeDecalManager::m_SE_RTTI("SeDecalManager", &SeManagerBase::m_SE_RTTI, "SeDecalManager", reinterpret_cast<SeManagerBase**>(&SeDecalManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDecalManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeDecalManager>, &SePlacementNew<SeDecalManager>, &RttiSlRegisterHandler<SeDecalManager>, &RttiOnCreateObjectFromFile<SeDecalManager>);  // 0x00EA96B8
SE_RTTI SeDefinitionDecalNode::m_SE_RTTI("SeDefinitionDecalNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionDecalNode", reinterpret_cast<SeManagerBase**>(&SeDecalManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionDecalNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionDecalNode>, &SePlacementNew<SeDefinitionDecalNode>, &RttiSlRegisterHandler<SeDefinitionDecalNode>, &RttiOnCreateObjectFromFile<SeDefinitionDecalNode>);  // 0x00EA64D8
SE_RTTI SeInstanceDecalNode::m_SE_RTTI("SeInstanceDecalNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceDecalNode", reinterpret_cast<SeManagerBase**>(&SeDecalManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceDecalNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceDecalNode>, &SePlacementNew<SeInstanceDecalNode>, &RttiSlRegisterHandler<SeInstanceDecalNode>, &RttiOnCreateObjectFromFile<SeInstanceDecalNode>);  // 0x00EB0FD8
SE_RTTI SeInstanceEntityDecalsNode::m_SE_RTTI("SeInstanceEntityDecalsNode", &SeInstanceEntityNode::m_SE_RTTI, "SeInstanceEntityDecalsNode", reinterpret_cast<SeManagerBase**>(&SeDecalManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceEntityDecalsNode), 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceEntityDecalsNode>, &SePlacementNew<SeInstanceEntityDecalsNode>, &RttiSlRegisterHandler<SeInstanceEntityDecalsNode>, &RttiOnCreateObjectFromFile<SeInstanceEntityDecalsNode>);  // 0x00EBBFC8
