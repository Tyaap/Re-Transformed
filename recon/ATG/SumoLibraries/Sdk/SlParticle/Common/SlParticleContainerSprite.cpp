#include "SlMemory/Common/SlMemory.h"
#include "SlParticleContainer.h"
#include "SlMaths/Common/SlSimd.h"
#include "SePointerArray.h"
#include "SlParticleSystem.h"
#include "SlParticleEmitter.h"
#include "SlParticleAffectorClasses.h"
#include "SlParticleStyle.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlParticleContainerTypes.h"
#include "SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"

SlParticleContainer_Sprite::SlParticleContainer_Sprite()
{
	m_updateFuncIndex = 0;
}
