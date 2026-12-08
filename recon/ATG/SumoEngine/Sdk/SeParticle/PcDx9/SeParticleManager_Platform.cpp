
#include "SlMemory/Common/SlMemory.h"
#include "SeParticleManager_Platform.h"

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
