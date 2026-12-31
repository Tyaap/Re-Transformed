// The SE_RTTI registrations of SeSky_Attributes.cpp.

#include "SeRender/Common/SeSky.h"
#include "SeRender/Common/SeSkyManager.h"
#include "SeRender/Common/SeEntity.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(SeSkyManager, SeManagerBase, SeSkyManager);  // 0x00EAFA78
SE_RTTI_DEFINE(SeDefinitionSkyNode, SeDefinitionEntityNode, SeSkyManager);  // 0x00EAC178
SE_RTTI_DEFINE(SeInstanceSkyNode, SeInstanceEntityNode, SeSkyManager);  // 0x00EA91F8
