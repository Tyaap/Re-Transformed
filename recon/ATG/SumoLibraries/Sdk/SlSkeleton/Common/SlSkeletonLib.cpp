// SlSkeletonLib.cpp: split from SlSkeletonPose.cpp (the Wii U object SlSkeletonLib holds SlSkeletonLib::Init).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonLib.h"
#include "SlSkeletonRegistration.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeleton.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonAllocator.h"
#include <string.h>

// The skeleton resource type's handlers: a skeleton needs nothing
// done when it loads or unloads (the other "return 0" functions).
unsigned int SlSkeletonRegistration::RegisterSkeleton(void*, unsigned int, void*, unsigned int, void*)
{
	return 0;
}

unsigned int SlSkeletonRegistration::UnRegisterSkeleton(void*, unsigned int, void*, unsigned int, void*)
{
	return 0;
}

// On PC the registration is part of SlSkeletonLib::Init; the Wii U keeps the registration in its
// own object (SlSkeletonRegistration).
void SlSkeletonRegistration::Init()
{
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<11>::Calc("SlSkeleton", kFnvOffsetBasis) >> 4, &RegisterSkeleton);
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<11>::Calc("SlSkeleton", kFnvOffsetBasis) >> 4, &UnRegisterSkeleton);
}

// The library's allocator functions (when given), then the skeleton resource type's handlers.
void SlSkeletonLib::Init(const SlSkeletonLibInitParams& params)
{
	const SlAllocator::HeapAllocator* const allocator = params.m_pAllocator;
	if (allocator != 0)
	{
		g_SlSkeletonAllocator = *allocator;
	}
	SlSkeletonRegistration::Init();
}
