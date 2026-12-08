// The SE_RTTI registrations of Water13SplashDefinitions.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Water/Common/Water13SplashDefinitions.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Water/Common/WaterManager.h"

SE_RTTI Water13SurfaceWavesDefNode::m_SE_RTTI("Water13SurfaceWavesDefNode", &SeDefinitionNode::m_SE_RTTI, "Water13SurfaceWavesDefNode", reinterpret_cast<SeManagerBase**>(&WaterManager::ms_pSE_RTTI_SINGLETON), sizeof(Water13SurfaceWavesDefNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<Water13SurfaceWavesDefNode>, &SePlacementNew<Water13SurfaceWavesDefNode>, &RttiSlRegisterHandler<Water13SurfaceWavesDefNode>, &RttiOnCreateObjectFromFile<Water13SurfaceWavesDefNode>);  // 0x00EBC488
