#pragma once
#include "ServiceBase.h"

class Racer;

class NightsRingsService : public ServiceBase
{
public:
	virtual ~NightsRingsService(); // 0x008B79F0
	virtual void InitialiseService(); // 0x008B7A30
	virtual void SetServiceObject(void* value) { m_pRacer = static_cast<Racer*>(value); } // 0x00609E50
	virtual void UpdateService(float); // 0x0068CB30
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): updates nothing (an empty
	// update)
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	void Reset();

	NightsRingsService();  // 0x008B79D0

	Racer* m_pRacer; // +0x14
	void* m_pRingOwner; // +0x18
	unsigned int m_ringIds[16]; // +0x1C
	unsigned int m_ringCount; // +0x5C
};
