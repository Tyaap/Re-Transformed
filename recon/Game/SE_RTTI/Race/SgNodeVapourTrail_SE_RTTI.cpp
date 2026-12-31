// The SE_RTTI registrations of SgNodeVapourTrail.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/SgNodeVapourTrail.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/DriftZone.h"
#include "Libraries/Race/Source/GameEffectSlipstream.h"

SE_RTTI_DEFINE(SeTrailManager, SeManagerBase, SeTrailManager);  // 0x00EB9500
SE_RTTI_DEFINE(SeDefinitionNodeVapourTrail, SeDefinitionTransformNode, SeTrailManager);  // 0x00EBA5A0
SE_RTTI_DEFINE(SeDefinitionNodeDriftZone, SeDefinitionTransformNode, SeTrailManager);  // 0x00EB41C0
SE_RTTI_DEFINE(SeDefinitionNodeSlipstream, SeDefinitionTransformNode, SeTrailManager);  // 0x00EA51D8
SE_RTTI_DEFINE(SeInstanceNodeVapourTrail, SeInstanceTransformNode, SeTrailManager);  // 0x00EB4430
SE_RTTI_DEFINE(SeInstanceNodeDriftZone, SeInstanceTransformNode, SeTrailManager);  // 0x00EB7F98
SE_RTTI_DEFINE(SeInstanceNodeSlipstream, SeInstanceTransformNode, SeTrailManager);  // 0x00EA2970
