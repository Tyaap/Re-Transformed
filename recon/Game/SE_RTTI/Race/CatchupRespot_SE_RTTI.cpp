// The SE_RTTI registrations of CatchupRespot.cpp.

#include "Libraries/Race/Source/CatchupRespot.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"

SE_RTTI_DEFINE(CatchupRespotDefinitionNode, SeDefinitionTransformNode, TriggerPhantomManager);  // 0x00EBE5C8
SE_RTTI_DEFINE(CatchupRespotInstanceNode, SeInstanceTransformNode, TriggerPhantomManager);  // 0x00EB67D0
SE_RTTI_DEFINE(DistanceRespotDefinitionNode, SeDefinitionTransformNode, TriggerPhantomManager);  // 0x00E9D528
SE_RTTI_DEFINE(DistanceRespotInstanceNode, SeInstanceTransformNode, TriggerPhantomManager);  // 0x00EAC898
