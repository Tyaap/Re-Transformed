// The SE_RTTI registrations of SeCubeMapRenderer.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeUtils/Common/SeCubeMapRenderer.h"
#include "SeUtils/Common/SeUtilsManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeDefinitionCubeMapRendererNode::m_SE_RTTI("SeDefinitionCubeMapRendererNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionCubeMapRendererNode", reinterpret_cast<SeManagerBase**>(&SeUtilsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionCubeMapRendererNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionCubeMapRendererNode>, &SePlacementNew<SeDefinitionCubeMapRendererNode>, &RttiSlRegisterHandler<SeDefinitionCubeMapRendererNode>, &RttiOnCreateObjectFromFile<SeDefinitionCubeMapRendererNode>);  // 0x00EA5698
SE_RTTI SeInstanceCubeMapRendererNode::m_SE_RTTI("SeInstanceCubeMapRendererNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceCubeMapRendererNode", reinterpret_cast<SeManagerBase**>(&SeUtilsManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceCubeMapRendererNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceCubeMapRendererNode>, &SePlacementNew<SeInstanceCubeMapRendererNode>, &RttiSlRegisterHandler<SeInstanceCubeMapRendererNode>, &RttiOnCreateObjectFromFile<SeInstanceCubeMapRendererNode>);  // 0x00EA7578
