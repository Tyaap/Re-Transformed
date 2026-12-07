// The SE_RTTI registrations of WaterShader3Definition.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Water/Common/WaterShader3Definition.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

SE_RTTI WaterShader3DefinitionNode::m_SE_RTTI("WaterShader3DefinitionNode", &ShaderDefinitionBaseNode::m_SE_RTTI, "WaterShader3DefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), 0x1E0, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WaterShader3DefinitionNode>, &SePlacementNew<WaterShader3DefinitionNode>, &RttiSlRegisterHandler<WaterShader3DefinitionNode>, &RttiOnCreateObjectFromFile<WaterShader3DefinitionNode>);  // 0x00EACFB8
