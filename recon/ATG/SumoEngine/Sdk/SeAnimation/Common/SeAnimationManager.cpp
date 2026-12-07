// SeAnimationManager.cpp: split from SeAnimation_Attributes.cpp (the Wii U object SeAnimationManager holds these functions).
#include "SeCore/Common/SeRTTI.h"
#include "SeAnimationManager.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeAnimation/Common/SeAnimationNodes.h"

#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonAllocator.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"

SeAnimationManager::SeAnimationManager()
{
}
