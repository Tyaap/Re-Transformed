// The SE_RTTI registrations of NavPath.cpp.

#include "Libraries/Navigation/Game/Source/NavPath.h"

#include "SeCore/Common/SeRTTI.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Navigation/Game/Source/NavPathManager.h"
#include "SeSceneGraph/Common/SeLocator.h"

SE_RTTI NavPathDefinitionNode::m_SE_RTTI("NavPathDefinitionNode", &SeDefinitionEntityNode::m_SE_RTTI, "NavPathDefinitionNode", reinterpret_cast<SeManagerBase**>(&NavPathManager::ms_pSE_RTTI_SINGLETON), 0xE0, 224, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<NavPathDefinitionNode>, &SePlacementNew<NavPathDefinitionNode>, &RttiSlRegisterHandler<NavPathDefinitionNode>, &RttiOnCreateObjectFromFile<NavPathDefinitionNode>);  // 0x00E9D788
SE_RTTI NavPathInstanceNode::m_SE_RTTI("NavPathInstanceNode", &SeInstanceEntityNode::m_SE_RTTI, "NavPathInstanceNode", reinterpret_cast<SeManagerBase**>(&NavPathManager::ms_pSE_RTTI_SINGLETON), 0x190, 384, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<NavPathInstanceNode>, &SePlacementNew<NavPathInstanceNode>, &RttiSlRegisterHandler<NavPathInstanceNode>, &RttiOnCreateObjectFromFile<NavPathInstanceNode>);  // 0x00EA5438
SE_RTTI NavPathNodeDefinitionNode::m_SE_RTTI("NavPathNodeDefinitionNode", &SeDefinitionLocatorNode::m_SE_RTTI, "NavPathNodeDefinitionNode", reinterpret_cast<SeManagerBase**>(&NavPathManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<NavPathNodeDefinitionNode>, &SePlacementNew<NavPathNodeDefinitionNode>, &RttiSlRegisterHandler<NavPathNodeDefinitionNode>, &RttiOnCreateObjectFromFile<NavPathNodeDefinitionNode>);  // 0x00EA1FF0
SE_RTTI NavPathNodeInstanceNode::m_SE_RTTI("NavPathNodeInstanceNode", &SeInstanceLocatorNode::m_SE_RTTI, "NavPathNodeInstanceNode", reinterpret_cast<SeManagerBase**>(&NavPathManager::ms_pSE_RTTI_SINGLETON), 0x1D0, 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<NavPathNodeInstanceNode>, &SePlacementNew<NavPathNodeInstanceNode>, &RttiSlRegisterHandler<NavPathNodeInstanceNode>, &RttiOnCreateObjectFromFile<NavPathNodeInstanceNode>);  // 0x00EBCE08
