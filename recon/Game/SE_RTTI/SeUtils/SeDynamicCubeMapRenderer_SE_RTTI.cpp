// The SE_RTTI registrations of SeDynamicCubeMapRenderer.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeUtils/Common/SeDynamicCubeMapRenderer.h"
#include "SeUtils/Common/SeUtilsManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeDefinitionDynamicCubeMapRendererNode::m_SE_RTTI("SeDefinitionDynamicCubeMapRendererNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionDynamicCubeMapRendererNode", reinterpret_cast<SeManagerBase**>(&SeUtilsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionDynamicCubeMapRendererNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionDynamicCubeMapRendererNode>, &SePlacementNew<SeDefinitionDynamicCubeMapRendererNode>, &RttiSlRegisterHandler<SeDefinitionDynamicCubeMapRendererNode>, &RttiOnCreateObjectFromFile<SeDefinitionDynamicCubeMapRendererNode>);  // 0x00EB6310
SE_RTTI SeInstanceDynamicCubeMapRendererNode::m_SE_RTTI("SeInstanceDynamicCubeMapRendererNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceDynamicCubeMapRendererNode", reinterpret_cast<SeManagerBase**>(&SeUtilsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceDynamicCubeMapRendererNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceDynamicCubeMapRendererNode>, &SePlacementNew<SeInstanceDynamicCubeMapRendererNode>, &RttiSlRegisterHandler<SeInstanceDynamicCubeMapRendererNode>, &RttiOnCreateObjectFromFile<SeInstanceDynamicCubeMapRendererNode>);  // 0x00EBACC0
