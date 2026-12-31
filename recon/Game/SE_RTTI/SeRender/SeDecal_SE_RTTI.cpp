// The SE_RTTI registrations of SeDecal.cpp.

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeRender/Common/SeDecal.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeRender/Common/SeEntity.h"

SE_RTTI_DEFINE(SeDecalManager, SeManagerBase, SeDecalManager);  // 0x00EA96B8
SE_RTTI_DEFINE(SeDefinitionDecalNode, SeDefinitionTransformNode, SeDecalManager);  // 0x00EA64D8
SE_RTTI_DEFINE(SeInstanceDecalNode, SeInstanceTransformNode, SeDecalManager);  // 0x00EB0FD8
SE_RTTI_DEFINE(SeInstanceEntityDecalsNode, SeInstanceEntityNode, SeDecalManager);  // 0x00EBBFC8
