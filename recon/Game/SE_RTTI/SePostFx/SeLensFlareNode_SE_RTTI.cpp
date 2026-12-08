// The SE_RTTI registrations of SeLensFlareNode.cpp.

#include "SePostFx/Common/SeLensFlareNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SePostFx/Common/SePostFxManager.h"

SE_RTTI SeDefinitionLensFlareNode::m_SE_RTTI("SeDefinitionLensFlareNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionLensFlareNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionLensFlareNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionLensFlareNode>, &SePlacementNew<SeDefinitionLensFlareNode>, &RttiSlRegisterHandler<SeDefinitionLensFlareNode>, &RttiOnCreateObjectFromFile<SeDefinitionLensFlareNode>);  // 0x00EA45F8
SE_RTTI SeInstanceLensFlareNode::m_SE_RTTI("SeInstanceLensFlareNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceLensFlareNode", reinterpret_cast<SeManagerBase**>(&SePostFxManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceLensFlareNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceLensFlareNode>, &SePlacementNew<SeInstanceLensFlareNode>, &RttiSlRegisterHandler<SeInstanceLensFlareNode>, &RttiOnCreateObjectFromFile<SeInstanceLensFlareNode>);  // 0x00EBB180
