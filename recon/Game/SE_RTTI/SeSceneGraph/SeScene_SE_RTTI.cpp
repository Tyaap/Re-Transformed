// The SE_RTTI registrations of SeScene.cpp.

#include "SeSceneGraph/Common/SeDefinitionSceneNode.h"
#include "SeSceneGraph/Common/SeScene.h"

#include "SeSceneGraph/Common/SeTransform.h"

#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeSceneManager::m_SE_RTTI("SeSceneManager", &SeManagerBase::m_SE_RTTI, "SeSceneManager", reinterpret_cast<SeManagerBase**>(&SeSceneManager::ms_pSE_RTTI_SINGLETON), 0xF0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeSceneManager>, &SePlacementNew<SeSceneManager>, &RttiSlRegisterHandler<SeSceneManager>, &RttiOnCreateObjectFromFile<SeSceneManager>);  // 0x00EA8F98
SE_RTTI SeDefinitionSceneNode::m_SE_RTTI("SeDefinitionSceneNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionSceneNode", reinterpret_cast<SeManagerBase**>(&SeSceneManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionSceneNode>, &SePlacementNew<SeDefinitionSceneNode>, &RttiSlRegisterHandler<SeDefinitionSceneNode>, &RttiOnCreateObjectFromFile<SeDefinitionSceneNode>);  // 0x00EA1B30
SE_RTTI SeInstanceSceneNode::m_SE_RTTI("SeInstanceSceneNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceSceneNode", reinterpret_cast<SeManagerBase**>(&SeSceneManager::ms_pSE_RTTI_SINGLETON), 0x170, 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceSceneNode>, &SePlacementNew<SeInstanceSceneNode>, &RttiSlRegisterHandler<SeInstanceSceneNode>, &RttiOnCreateObjectFromFile<SeInstanceSceneNode>);  // 0x00EAE2B8
