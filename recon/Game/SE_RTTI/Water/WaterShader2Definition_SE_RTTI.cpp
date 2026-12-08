// The SE_RTTI registrations of WaterShader2Definition.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Water/Common/WaterShader2Definition.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

SE_RTTI WaterShader2DefinitionNode::m_SE_RTTI("WaterShader2DefinitionNode", &ShaderDefinitionBaseNode::m_SE_RTTI, "WaterShader2DefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(WaterShader2DefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WaterShader2DefinitionNode>, &SePlacementNew<WaterShader2DefinitionNode>, &RttiSlRegisterHandler<WaterShader2DefinitionNode>, &RttiOnCreateObjectFromFile<WaterShader2DefinitionNode>);  // 0x00EB86C0
