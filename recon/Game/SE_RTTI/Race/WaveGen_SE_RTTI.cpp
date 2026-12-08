// The SE_RTTI registrations of WaveGen.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/WaveGen.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI WaveGenDefinitionNode::m_SE_RTTI("WaveGenDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "WaveGenDefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(WaveGenDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WaveGenDefinitionNode>, &SePlacementNew<WaveGenDefinitionNode>, &RttiSlRegisterHandler<WaveGenDefinitionNode>, &RttiOnCreateObjectFromFile<WaveGenDefinitionNode>);  // 0x00EA0E28
SE_RTTI WaveGenInstanceNode::m_SE_RTTI("WaveGenInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "WaveGenInstanceNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(WaveGenInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WaveGenInstanceNode>, &SePlacementNew<WaveGenInstanceNode>, &RttiSlRegisterHandler<WaveGenInstanceNode>, &RttiOnCreateObjectFromFile<WaveGenInstanceNode>);  // 0x00EAA758
SE_RTTI TidalWaveGenDefinitionNode::m_SE_RTTI("TidalWaveGenDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "TidalWaveGenDefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(TidalWaveGenDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<TidalWaveGenDefinitionNode>, &SePlacementNew<TidalWaveGenDefinitionNode>, &RttiSlRegisterHandler<TidalWaveGenDefinitionNode>, &RttiOnCreateObjectFromFile<TidalWaveGenDefinitionNode>);  // 0x00EB6EF0
SE_RTTI TidalWaveGenInstanceNode::m_SE_RTTI("TidalWaveGenInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "TidalWaveGenInstanceNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(TidalWaveGenInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<TidalWaveGenInstanceNode>, &SePlacementNew<TidalWaveGenInstanceNode>, &RttiSlRegisterHandler<TidalWaveGenInstanceNode>, &RttiOnCreateObjectFromFile<TidalWaveGenInstanceNode>);  // 0x00EBD788
