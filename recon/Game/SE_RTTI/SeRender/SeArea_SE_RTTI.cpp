// The SE_RTTI registrations of SeArea.cpp.

#include "SeRender/Common/SeAreaManager.h"
#include "SeRender/Common/SeArea.h"
#include "SeRender/Common/SeInstanceAreaNode.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeAreaManager, SeManagerBase, SeAreaManager);  // 0x00EB6A30
SE_RTTI_DEFINE(SeDefinitionAreaNode, SeDefinitionEntityNode, SeAreaManager);  // 0x00EA3ED0
SE_RTTI_DEFINE(SeInstanceAreaNode, SeInstanceEntityNode, SeAreaManager);  // 0x00E9FD88
