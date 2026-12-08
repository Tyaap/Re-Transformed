// The SE_RTTI registrations of TriggerPhantomNode.cpp.

#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI TriggerPhantomDefinitionNode::m_SE_RTTI("TriggerPhantomDefinitionNode", &SeDefinitionTransformNode::m_SE_RTTI, "TriggerPhantomDefinitionNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(TriggerPhantomDefinitionNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<TriggerPhantomDefinitionNode>, &SePlacementNew<TriggerPhantomDefinitionNode>, &RttiSlRegisterHandler<TriggerPhantomDefinitionNode>, &RttiOnCreateObjectFromFile<TriggerPhantomDefinitionNode>);  // 0x00EA0BC8

SE_RTTI TriggerPhantomInstanceNode::m_SE_RTTI("TriggerPhantomInstanceNode", &SeInstanceTransformNode::m_SE_RTTI, "TriggerPhantomInstanceNode", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(TriggerPhantomInstanceNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<TriggerPhantomInstanceNode>, &SePlacementNew<TriggerPhantomInstanceNode>, &RttiSlRegisterHandler<TriggerPhantomInstanceNode>, &RttiOnCreateObjectFromFile<TriggerPhantomInstanceNode>);  // 0x00EB3380

SE_RTTI CameraShakeParamsInstance::m_SE_RTTI("CameraShakeParamsInstance", &SeInstanceNode::m_SE_RTTI, "CameraShakeParamsInstance", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(CameraShakeParamsInstance), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<CameraShakeParamsInstance>, &SePlacementNew<CameraShakeParamsInstance>, &RttiSlRegisterHandler<CameraShakeParamsInstance>, &RttiOnCreateObjectFromFile<CameraShakeParamsInstance>);  // 0x00EA58F8

SE_RTTI CameraShakeParamsDef::m_SE_RTTI("CameraShakeParamsDef", &SeDefinitionNode::m_SE_RTTI, "CameraShakeParamsDef", reinterpret_cast<SeManagerBase**>(&TriggerPhantomManager::ms_pSE_RTTI_SINGLETON), sizeof(CameraShakeParamsDef), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<CameraShakeParamsDef>, &SePlacementNew<CameraShakeParamsDef>, &RttiSlRegisterHandler<CameraShakeParamsDef>, &RttiOnCreateObjectFromFile<CameraShakeParamsDef>);  // 0x00EA3550

TriggerPhantomDefinitionNode::TriggerPhantomDefinitionNode()
{
	m_widthRadius = 1.0f;
	m_height = 1.0f;
	m_shape = eTriggerPhantomShape_Sphere;
	m_sendChildMessages = 0;
	m_depth = 1.0f;
}
