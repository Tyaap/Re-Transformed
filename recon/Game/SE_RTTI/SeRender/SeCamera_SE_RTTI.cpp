// The SE_RTTI registrations of SeCamera.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeRender/Common/SeCamera.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

SE_RTTI_DEFINE(SeCameraManager, SeManagerBase, SeCameraManager);  // 0x00EB8DE0
SE_RTTI_DEFINE(SeDefinitionCameraNode, SeDefinitionNode, SeCameraManager);  // 0x00EB5990
SE_RTTI_DEFINE(SeInstanceCameraNode, SeInstanceTransformNode, SeCameraManager);  // 0x00EB1958
