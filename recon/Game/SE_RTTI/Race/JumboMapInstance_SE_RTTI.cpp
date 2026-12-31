// The SE_RTTI registrations of JumboMapInstance.cpp.

#include "Libraries/Race/Source/RacingGame/JumboMapInstance.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Race/Source/RaceNodeManager.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(JumboMapDefinitionNode, SeDefinitionTransformNode, RaceNodeManager);  // 0x00EABA58
SE_RTTI_DEFINE(JumboMapInstanceNode, SeInstanceTransformNode, RaceNodeManager);  // 0x00E9C220
