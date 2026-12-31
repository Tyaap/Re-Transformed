// The SE_RTTI registrations of SeSpline.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeUtils/Common/SeSpline.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeSpline_Attributes.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI_DEFINE(SeSplineManager, SeManagerBase, SeSplineManager);  // 0x00EAEE98
SE_RTTI_DEFINE(SeDefinitionSplinePoint, SeDefinitionTransformNode, SeSplineManager);  // 0x00EAD938
SE_RTTI_DEFINE(SeInstanceSplinePoint, SeInstanceTransformNode, SeSplineManager);  // 0x00EBA340
SE_RTTI_DEFINE(SeDefinitionSplineNode, SeDefinitionTransformNode, SeSplineManager);  // 0x00EAF0F8
SE_RTTI_DEFINE(SeInstanceSplineNode, SeInstanceTransformNode, SeSplineManager);  // 0x00EA2250
