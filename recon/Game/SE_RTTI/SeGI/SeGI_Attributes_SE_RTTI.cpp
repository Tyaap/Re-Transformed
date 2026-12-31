// The SE_RTTI registrations of SeGI_Attributes.cpp.

#include "SeGI/Common/SeGiDefinitionCameraVolume.h"
#include "SeGI/Common/SeGiDefinitionVolume.h"
#include "SeGI/Common/SeGINodes.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeGI/Common/SeGIManager.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(SeGiDefinitionVolume, SeDefinitionTransformNode, SeGIManager);  // 0x00EA6738
SE_RTTI_DEFINE(SeGiInstanceVolume, SeInstanceTransformNode, SeGIManager);  // 0x00EBDC48
SE_RTTI_DEFINE(SeGiDefinitionCameraVolume, SeDefinitionTransformNode, SeGIManager);  // 0x00EB1E18
SE_RTTI_DEFINE(SeGiInstanceCameraVolume, SeInstanceTransformNode, SeGIManager);  // 0x00E9CE08
