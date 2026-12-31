// The SE_RTTI registrations of SeFile.cpp.

#include "SeResource/Common/SeFile.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeResource/Common/SeResource.h"

SE_RTTI_DEFINE(SeFile, SeDefinitionNode, SeResourceManager);  // 0x00EA3090
SE_RTTI_DEFINE(SeBinaryFile, SeFile, SeResourceManager);  // 0x00E9E828
