// The SE_RTTI registrations of SeScene.cpp.

#include "SeSceneGraph/Common/SeDefinitionSceneNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeSceneManager, SeManagerBase, SeSceneManager);  // 0x00EA8F98
SE_RTTI_DEFINE(SeDefinitionSceneNode, SeDefinitionTransformNode, SeSceneManager);  // 0x00EA1B30
SE_RTTI_DEFINE(SeInstanceSceneNode, SeInstanceTransformNode, SeSceneManager);  // 0x00EAE2B8
