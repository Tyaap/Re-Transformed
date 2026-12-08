// The SE_RTTI registrations of SeTexture.cpp.

#include "SeRender/Common/SeTexture.h"
#include "SeRender/Common/SeInstanceTextureNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeDefinitionTextureNode::m_SE_RTTI("SeDefinitionTextureNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionTextureNode", reinterpret_cast<SeManagerBase**>(&SeTextureManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionTextureNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionTextureNode>, &SePlacementNew<SeDefinitionTextureNode>, &RttiSlRegisterHandler<SeDefinitionTextureNode>, &RttiOnCreateObjectFromFile<SeDefinitionTextureNode>);  // 0x00E9D068
SE_RTTI SeInstanceTextureNode::m_SE_RTTI("SeInstanceTextureNode", &SeInstanceNode::m_SE_RTTI, "SeInstanceTextureNode", reinterpret_cast<SeManagerBase**>(&SeTextureManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceTextureNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceTextureNode>, &SePlacementNew<SeInstanceTextureNode>, &RttiSlRegisterHandler<SeInstanceTextureNode>, &RttiOnCreateObjectFromFile<SeInstanceTextureNode>);  // 0x00EB73B0
