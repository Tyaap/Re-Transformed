// The SE_RTTI registrations of SeTexture.cpp.

#include "SeRender/Common/SeTexture.h"
#include "SeRender/Common/SeInstanceTextureNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeDefinitionTextureNode, SeDefinitionNode, SeTextureManager);  // 0x00E9D068
SE_RTTI_DEFINE(SeInstanceTextureNode, SeInstanceNode, SeTextureManager);  // 0x00EB73B0
