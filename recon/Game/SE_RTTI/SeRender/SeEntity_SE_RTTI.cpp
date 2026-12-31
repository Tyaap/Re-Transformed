// The SE_RTTI registrations of SeEntity.cpp.

#include "SeRender/Common/SeEntity.h"
#include "SeRender/Common/SeEntityManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(SeEntityManager, SeManagerBase, SeEntityManager);  // 0x00E9B178
SE_RTTI_DEFINE(SeDefinitionEntityNode, SeDefinitionTransformNode, SeEntityManager);  // 0x00EB2798
SE_RTTI_DEFINE(SeInstanceEntityNode, SeInstanceTransformNode, SeEntityManager);  // 0x00E9D9E8
