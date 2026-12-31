// The SE_RTTI registrations of TriggerPhantomNode.cpp.

#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(TriggerPhantomDefinitionNode, SeDefinitionTransformNode, TriggerPhantomManager);  // 0x00EA0BC8

SE_RTTI_DEFINE(TriggerPhantomInstanceNode, SeInstanceTransformNode, TriggerPhantomManager);  // 0x00EB3380

SE_RTTI_DEFINE(CameraShakeParamsInstance, SeInstanceNode, TriggerPhantomManager);  // 0x00EA58F8

SE_RTTI_DEFINE(CameraShakeParamsDef, SeDefinitionNode, TriggerPhantomManager);  // 0x00EA3550

TriggerPhantomDefinitionNode::TriggerPhantomDefinitionNode()
{
	m_widthRadius = 1.0f;
	m_height = 1.0f;
	m_shape = eTriggerPhantomShape_Sphere;
	m_sendChildMessages = 0;
	m_depth = 1.0f;
}
