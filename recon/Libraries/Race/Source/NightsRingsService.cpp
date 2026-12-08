// The service that counts the rings flown through in a Nights style flight: the node whose rings
// are counted, the ids of the rings already flown through and their count.
#include "SlMemory/Common/SlMemory.h"
#include "NightsRingsService.h"
#include "VehicleAudioTweaks.h"

// the constructor: MessageReceiver's
NightsRingsService::NightsRingsService()
{
}

void NightsRingsService::UpdateService(float)
{
}

NightsRingsService::~NightsRingsService()
{
	m_pRacer = 0;
}

void NightsRingsService::Reset()
{
	m_pRingOwner = 0;
	for (unsigned int i = 0; i < 16; ++i)
	{
		m_ringIds[i] = 0;
	}
	m_ringCount = 0;
}

void NightsRingsService::InitialiseService()
{
	Reset();
}
