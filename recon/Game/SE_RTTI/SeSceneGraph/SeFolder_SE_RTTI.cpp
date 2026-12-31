// The SE_RTTI registrations of SeFolder.cpp.

#include "SeSceneGraph/Common/SeDefinitionFolderNode.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeFolderManager, SeManagerBase, SeFolderManager);  // 0x00EB99C0
SE_RTTI_DEFINE(SeDefinitionFolderNode, SeDefinitionTransformNode, SeFolderManager);  // 0x00EB5BF0
SE_RTTI_DEFINE(SeInstanceFolderNode, SeInstanceTransformNode, SeFolderManager);  // 0x00EA2E30
