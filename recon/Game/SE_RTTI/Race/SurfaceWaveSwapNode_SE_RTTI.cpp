// The SE_RTTI registrations of SurfaceWaveSwapNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/Race/Source/SurfaceWaveSwapNode.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

SE_RTTI SurfaceWaveSwapDefinitionNode::m_SE_RTTI("SurfaceWaveSwapDefinitionNode", &SeDefinitionNode::m_SE_RTTI, "SurfaceWaveSwapDefinitionNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(SurfaceWaveSwapDefinitionNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SurfaceWaveSwapDefinitionNode>, &SePlacementNew<SurfaceWaveSwapDefinitionNode>, &RttiSlRegisterHandler<SurfaceWaveSwapDefinitionNode>, &RttiOnCreateObjectFromFile<SurfaceWaveSwapDefinitionNode>);  // 0x00EA6998
SE_RTTI SurfaceWaveSwapInstanceNode::m_SE_RTTI("SurfaceWaveSwapInstanceNode", &SeInstanceNode::m_SE_RTTI, "SurfaceWaveSwapInstanceNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(SurfaceWaveSwapInstanceNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SurfaceWaveSwapInstanceNode>, &SePlacementNew<SurfaceWaveSwapInstanceNode>, &RttiSlRegisterHandler<SurfaceWaveSwapInstanceNode>, &RttiOnCreateObjectFromFile<SurfaceWaveSwapInstanceNode>);  // 0x00EADB98
