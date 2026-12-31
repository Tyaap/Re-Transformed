// The SE_RTTI registrations of SeTransform.cpp.

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeTransformManager, SeManagerBase, SeTransformManager);  // 0x00EBB8A8
SE_RTTI_DEFINE(SeDefinitionTransformNode, SeDefinitionNode, SeTransformManager);  // 0x00EAC638
SE_RTTI_DEFINE(SeInstanceTransformNode, SeInstanceNode, SeTransformManager);  // 0x00EBDEA8
