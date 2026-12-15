#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;
class SeInstanceTransformNode;

class RacerCarriedObject : public ServiceBase
{
public:
	virtual ~RacerCarriedObject(); // 0x00898E90
	virtual void InitialiseService(); // 0x0075B850
	virtual void SetServiceObject(void*); // 0x005028B0
	virtual void UpdateService(float); // 0x00898BD0
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): its bob and pulse phases run on
	// dt
	virtual unsigned int UpdatesEveryTick() const { return 1; }

	void RemoveObject();

	void Disable();  // 0x00898DE0
	RacerCarriedObject();  // 0x00898E10
	void CreateObject(int);  // 0x00898F50
	void Enable(int);  // 0x008990D0

	SePtr<SeInstanceTransformNode> m_pNode; // +0x14
	Racer* m_pRacer; // +0x1C
	float m_scale; // +0x20
	float m_pulsePhase; // +0x24
	float m_bobPhase; // +0x28
	unsigned char m_shown; // +0x2C
	unsigned char m_bob; // +0x2D
	unsigned char m_pulse; // +0x2E
};
