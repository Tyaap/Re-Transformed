// The SE_RTTI registrations of AfterburnerWaterShaderDefinition.cpp.

#include "Libraries/Water/Common/AfterburnerWaterShaderDefinition.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"

SE_RTTI AfterburnerWaterShaderDefinitionNode::m_SE_RTTI("AfterburnerWaterShaderDefinitionNode", &ShaderDefinitionBaseNode::m_SE_RTTI, "AfterburnerWaterShaderDefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), 0x1C0, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<AfterburnerWaterShaderDefinitionNode>, &SePlacementNew<AfterburnerWaterShaderDefinitionNode>, &RttiSlRegisterHandler<AfterburnerWaterShaderDefinitionNode>, &RttiOnCreateObjectFromFile<AfterburnerWaterShaderDefinitionNode>);  // 0x00EAF818
