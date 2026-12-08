// The SE_RTTI registrations of ViewportOverlayNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/Race/Source/RacingGame/ViewportOverlayNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeManagerViewportOverlay::m_SE_RTTI("SeManagerViewportOverlay", &SeManagerBase::m_SE_RTTI, "SeManagerViewportOverlay", reinterpret_cast<SeManagerBase**>(&SeManagerViewportOverlay::ms_pSE_RTTI_SINGLETON), sizeof(SeManagerViewportOverlay), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeManagerViewportOverlay>, &SePlacementNew<SeManagerViewportOverlay>, &RttiSlRegisterHandler<SeManagerViewportOverlay>, &RttiOnCreateObjectFromFile<SeManagerViewportOverlay>);  // 0x00EAF5B8
SE_RTTI SeDefinitionViewportOverlayNode::m_SE_RTTI("SeDefinitionViewportOverlayNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionViewportOverlayNode", reinterpret_cast<SeManagerBase**>(&SeManagerViewportOverlay::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionViewportOverlayNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionViewportOverlayNode>, &SePlacementNew<SeDefinitionViewportOverlayNode>, &RttiSlRegisterHandler<SeDefinitionViewportOverlayNode>, &RttiOnCreateObjectFromFile<SeDefinitionViewportOverlayNode>);  // 0x00EB22D8
SE_RTTI SeInstanceViewportOverlayNode::m_SE_RTTI("SeInstanceViewportOverlayNode", &SeInstanceNode::m_SE_RTTI, "SeInstanceViewportOverlayNode", reinterpret_cast<SeManagerBase**>(&SeManagerViewportOverlay::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceViewportOverlayNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceViewportOverlayNode>, &SePlacementNew<SeInstanceViewportOverlayNode>, &RttiSlRegisterHandler<SeInstanceViewportOverlayNode>, &RttiOnCreateObjectFromFile<SeInstanceViewportOverlayNode>);  // 0x00EB8B80
