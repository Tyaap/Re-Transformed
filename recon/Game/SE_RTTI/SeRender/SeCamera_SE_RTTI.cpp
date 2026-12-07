// The SE_RTTI registrations of SeCamera.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeRender/Common/SeCamera.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

SE_RTTI SeCameraManager::m_SE_RTTI("SeCameraManager", &SeManagerBase::m_SE_RTTI, "SeCameraManager", reinterpret_cast<SeManagerBase**>(&SeCameraManager::ms_pSE_RTTI_SINGLETON), 0xE0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeCameraManager>, &SePlacementNew<SeCameraManager>, &RttiSlRegisterHandler<SeCameraManager>, &RttiOnCreateObjectFromFile<SeCameraManager>);  // 0x00EB8DE0
SE_RTTI SeDefinitionCameraNode::m_SE_RTTI("SeDefinitionCameraNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionCameraNode", reinterpret_cast<SeManagerBase**>(&SeCameraManager::ms_pSE_RTTI_SINGLETON), 0xF0, 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionCameraNode>, &SePlacementNew<SeDefinitionCameraNode>, &RttiSlRegisterHandler<SeDefinitionCameraNode>, &RttiOnCreateObjectFromFile<SeDefinitionCameraNode>);  // 0x00EB5990
SE_RTTI SeInstanceCameraNode::m_SE_RTTI("SeInstanceCameraNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceCameraNode", reinterpret_cast<SeManagerBase**>(&SeCameraManager::ms_pSE_RTTI_SINGLETON), 0x2A0, 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceCameraNode>, &SePlacementNew<SeInstanceCameraNode>, &RttiSlRegisterHandler<SeInstanceCameraNode>, &RttiOnCreateObjectFromFile<SeInstanceCameraNode>);  // 0x00EB1958
