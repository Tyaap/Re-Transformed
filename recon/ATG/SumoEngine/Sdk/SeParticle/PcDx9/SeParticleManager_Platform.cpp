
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

// the PC platform part has nothing to open (the call reaches the shared empty function 0x0075B850)
void SeParticleManager_Platform::OnOpen()
{
}
