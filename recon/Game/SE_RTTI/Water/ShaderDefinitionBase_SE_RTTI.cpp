// The SE_RTTI registrations of ShaderDefinitionBase.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

SE_RTTI ShaderDefinitionBaseNode::m_SE_RTTI("ShaderDefinitionBaseNode", &SeDefinitionNode::m_SE_RTTI, "ShaderDefinitionBaseNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(ShaderDefinitionBaseNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<ShaderDefinitionBaseNode>, &SePlacementNew<ShaderDefinitionBaseNode>, &RttiSlRegisterHandler<ShaderDefinitionBaseNode>, &RttiOnCreateObjectFromFile<ShaderDefinitionBaseNode>);  // 0x00EABF18
