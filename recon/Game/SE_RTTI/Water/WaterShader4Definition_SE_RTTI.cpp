// The SE_RTTI registrations of WaterShader4Definition.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Water/Common/WaterShader4Definition.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

SE_RTTI WaterShader4DefinitionNode::m_SE_RTTI("WaterShader4DefinitionNode", &ShaderDefinitionBaseNode::m_SE_RTTI, "WaterShader4DefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(WaterShader4DefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WaterShader4DefinitionNode>, &SePlacementNew<WaterShader4DefinitionNode>, &RttiSlRegisterHandler<WaterShader4DefinitionNode>, &RttiOnCreateObjectFromFile<WaterShader4DefinitionNode>);  // 0x00EA8AD8
