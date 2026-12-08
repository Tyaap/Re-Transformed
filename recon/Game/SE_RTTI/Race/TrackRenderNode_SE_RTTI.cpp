// The SE_RTTI registrations of TrackRenderNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/TrackRenderNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"

SE_RTTI TrackRenderDefinitionNode::m_SE_RTTI("TrackRenderDefinitionNode", &SeDefinitionEntityNode::m_SE_RTTI, "TrackRenderDefinitionNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(TrackRenderDefinitionNode), 224, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<TrackRenderDefinitionNode>, &SePlacementNew<TrackRenderDefinitionNode>, &RttiSlRegisterHandler<TrackRenderDefinitionNode>, &RttiOnCreateObjectFromFile<TrackRenderDefinitionNode>);  // 0x00E9E5C8
SE_RTTI TrackRenderInstanceNode::m_SE_RTTI("TrackRenderInstanceNode", &SeInstanceEntityNode::m_SE_RTTI, "TrackRenderInstanceNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(TrackRenderInstanceNode), 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<TrackRenderInstanceNode>, &SePlacementNew<TrackRenderInstanceNode>, &RttiSlRegisterHandler<TrackRenderInstanceNode>, &RttiOnCreateObjectFromFile<TrackRenderInstanceNode>);  // 0x00EB4690
