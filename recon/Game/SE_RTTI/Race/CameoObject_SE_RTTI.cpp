// The SE_RTTI registrations of CameoObject.cpp.

#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/CameoObjectManager.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(CameoObjectDefinitionNode, SeDefinitionTransformNode, CameoObjectManager);  // 0x00EA6BF8
SE_RTTI_DEFINE(CameoObjectInstanceNode, SeInstanceTransformNode, CameoObjectManager);  // 0x00E9C6E0
