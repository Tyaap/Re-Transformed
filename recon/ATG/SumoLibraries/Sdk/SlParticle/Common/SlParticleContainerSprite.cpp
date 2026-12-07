// SlParticleContainerSprite.cpp: split from SlParticleContainer.cpp (the Wii U object SlParticleContainerSprite holds these functions).
#include "SlMemory/Common/SlMemory.h"
#include "SlParticleContainer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <string.h>
#include <new>
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SlParticleAffectorClasses.h"

#include "SlParticleStyle.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleContainerTypes.h"
#include "SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"

SlParticleContainer_Sprite::SlParticleContainer_Sprite()
{
	m_updateFuncIndex = 0;
}
