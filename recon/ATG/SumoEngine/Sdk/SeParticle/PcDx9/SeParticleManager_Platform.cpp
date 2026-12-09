
#include "SlMemory/Common/SlMemory.h"
#include "SeParticleManager_Platform.h"
#include "SlParticle/Common/SlParticleInitParams.h"

class SeParticleManager;

SeParticleManager_Platform::SeParticleManager_Platform(SeParticleManager* owner)
	: m_pOwner(owner)
{
}

SeParticleManager_Platform::~SeParticleManager_Platform()
{
}

// the PC platform part has nothing to open
void SeParticleManager_Platform::OnOpen()
{
}

void SeParticleManager_Platform::PlatformInit(SlParticleInitParams& params)
{
	params.m_memorySize = 0x2000;
}
