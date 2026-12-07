// The base class of the per-racer network "methods" (position, weapons ...): it keeps the racer
// (m_pRacer) and its network service (m_pService).
#include "SlMemory/Common/SlMemory.h"
#include "NetworkMethodBase.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Racer;
class RacerNetworkService;

NetworkMethodBase::NetworkMethodBase(Racer* racer, RacerNetworkService* service)
	: m_pRacer(racer)
	, m_pService(service)
{
}

NetworkMethodBase::~NetworkMethodBase()
{
}

void NetworkMethodBase::Init()
{
}
