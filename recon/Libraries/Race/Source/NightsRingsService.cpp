// The service that counts the rings flown through in a Nights style flight: the node whose rings
// are counted, the ids of the rings already flown through and their count (the original's NightsRing).
//
// The members are written by offset (the class has them
// in padding); kFirstCounter and kCounterCount are readings of the offsets.
#include "SlMemory/Common/SlMemory.h"
#include "NightsRingsService.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
// the constructor: MessageReceiver's, then this class's vtable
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
