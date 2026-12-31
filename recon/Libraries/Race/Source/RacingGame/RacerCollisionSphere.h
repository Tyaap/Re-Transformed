#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;
class SeNodeBase;

class RacerCollisionSphere : public ServiceBase
{
public:
	virtual ~RacerCollisionSphere(); // 0x007BEE80
	virtual void InitialiseService(); // 0x0075B850
	virtual void SetServiceObject(void* serviceObject); // 0x007BEDC0
	virtual void UpdateService(float deltaTime); // 0x007BEC00

	void Enable(float radius);  // 0x007BEDD0
	void Disable();  // 0x007BEDF0
	RacerCollisionSphere();  // 0x007BEE00

	SePtr<SeNodeBase> m_pServiceNode; // +0x14
	unsigned int m_unknown1C; // +0x1C
	float m_fRadius; // +0x20
	Racer* m_pRacer; // +0x24
	unsigned char m_bTouching[10]; // +0x28
	unsigned char m_bEnabled; // +0x32
};
