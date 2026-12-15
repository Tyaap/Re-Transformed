#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "ServiceBase.h"

class Message;
class Racer;

class VehicleScalingService : public ServiceBase
{
public:
	virtual ~VehicleScalingService(); // 0x007C1D50
	virtual void OnMsg(Message*) override; // 0x0068CB30
	virtual void InitialiseService(); // 0x007C1CE0
	virtual void SetServiceObject(void*); // 0x00609E50
	virtual void UpdateService(float); // 0x0068CB30
	// not in the original: updates at every fast tick (ServiceList::UpdateServices): updates nothing (an empty
	// update)
	virtual unsigned int UpdatesEveryTick() const { return 1; }
	virtual void Render(); // 0x0075B850

	void CustomScaleModify(float, float, float);  // 0x007C1D00
	VehicleScalingService();  // 0x007C1D20
	void ApplyScale(SlSimdMath::SlMatrix4&);  // 0x007C1D90

	Racer* m_pRacer; // +0x14
	int m_bEnabled; // +0x18
	Racer* m_pViewportRacer; // +0x1C
	float m_scaleX; // +0x20
	float m_scaleY; // +0x24
	float m_scaleZ; // +0x28
};
