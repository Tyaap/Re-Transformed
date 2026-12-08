// The SE_RTTI registrations of SeDOFNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SePostFx/Common/SeDOFNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SeDOFDefinitionNode::m_SE_RTTI("SeDOFDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "SeDOFDefinitionNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDOFDefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDOFDefinitionNode>, &SePlacementNew<SeDOFDefinitionNode>, &RttiSlRegisterHandler<SeDOFDefinitionNode>, &RttiOnCreateObjectFromFile<SeDOFDefinitionNode>);  // 0x00EB1238
SE_RTTI SeDOFInstanceNode::m_SE_RTTI("SeDOFInstanceNode", &SeInstanceNode::m_SE_RTTI, "SeDOFInstanceNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDOFInstanceNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDOFInstanceNode>, &SePlacementNew<SeDOFInstanceNode>, &RttiSlRegisterHandler<SeDOFInstanceNode>, &RttiOnCreateObjectFromFile<SeDOFInstanceNode>);  // 0x00EB4DB0
SE_RTTI SeDOFTargetDefinitionNode::m_SE_RTTI("SeDOFTargetDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "SeDOFTargetDefinitionNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDOFTargetDefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDOFTargetDefinitionNode>, &SePlacementNew<SeDOFTargetDefinitionNode>, &RttiSlRegisterHandler<SeDOFTargetDefinitionNode>, &RttiOnCreateObjectFromFile<SeDOFTargetDefinitionNode>);  // 0x00EAD478
SE_RTTI SeDOFTargetInstanceNode::m_SE_RTTI("SeDOFTargetInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "SeDOFTargetInstanceNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDOFTargetInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDOFTargetInstanceNode>, &SePlacementNew<SeDOFTargetInstanceNode>, &RttiSlRegisterHandler<SeDOFTargetInstanceNode>, &RttiOnCreateObjectFromFile<SeDOFTargetInstanceNode>);  // 0x00EABCB8
