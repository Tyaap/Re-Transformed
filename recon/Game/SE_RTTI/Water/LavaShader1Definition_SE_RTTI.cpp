// The SE_RTTI registrations of LavaShader1Definition.cpp.

#include "Libraries/Water/Common/LavaShader1Definition.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

SE_RTTI LavaShader1DefinitionNode::m_SE_RTTI("LavaShader1DefinitionNode", &ShaderDefinitionBaseNode::m_SE_RTTI, "LavaShader1DefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(LavaShader1DefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<LavaShader1DefinitionNode>, &SePlacementNew<LavaShader1DefinitionNode>, &RttiSlRegisterHandler<LavaShader1DefinitionNode>, &RttiOnCreateObjectFromFile<LavaShader1DefinitionNode>);  // 0x00E9F1A8
