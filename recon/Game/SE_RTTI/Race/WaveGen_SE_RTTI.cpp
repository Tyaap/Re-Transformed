// The SE_RTTI registrations of WaveGen.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/WaveGen.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI_DEFINE(WaveGenDefinitionNode, SeDefinitionTransformNode, WaterManager);  // 0x00EA0E28
SE_RTTI_DEFINE(WaveGenInstanceNode, SeInstanceTransformNode, WaterManager);  // 0x00EAA758
SE_RTTI_DEFINE(TidalWaveGenDefinitionNode, SeDefinitionTransformNode, WaterManager);  // 0x00EB6EF0
SE_RTTI_DEFINE(TidalWaveGenInstanceNode, SeInstanceTransformNode, WaterManager);  // 0x00EBD788
