// The SE_RTTI registrations of WeaponPodNode.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodNode.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI WeaponPodInstanceNode::m_SE_RTTI("WeaponPodInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "WeaponPodInstanceNode", reinterpret_cast<SeManagerBase**>(&WeaponPodManager::ms_pSE_RTTI_SINGLETON), sizeof(WeaponPodInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WeaponPodInstanceNode>, &SePlacementNew<WeaponPodInstanceNode>, &RttiSlRegisterHandler<WeaponPodInstanceNode>, &RttiOnCreateObjectFromFile<WeaponPodInstanceNode>);  // 0x00E9D2C8
SE_RTTI WeaponPodDefinitionNode::m_SE_RTTI("WeaponPodDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "WeaponPodDefinitionNode", reinterpret_cast<SeManagerBase**>(&WeaponPodManager::ms_pSE_RTTI_SINGLETON), sizeof(WeaponPodDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<WeaponPodDefinitionNode>, &SePlacementNew<WeaponPodDefinitionNode>, &RttiSlRegisterHandler<WeaponPodDefinitionNode>, &RttiOnCreateObjectFromFile<WeaponPodDefinitionNode>);  // 0x00EBE828
