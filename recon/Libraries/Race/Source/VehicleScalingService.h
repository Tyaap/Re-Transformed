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
	virtual void SetServiceObject(void* object); // 0x00609E50
	virtual void UpdateService(float); // 0x0068CB30
	virtual void Render(); // 0x0075B850

	void CustomScaleModify(float x, float y, float z);  // 0x007C1D00
	VehicleScalingService();  // 0x007C1D20
	void ApplyScale(SlSimdMath::SlMatrix4& matrix);  // 0x007C1D90

	Racer* m_pRacer; // +0x14
	int m_bEnabled; // +0x18
	Racer* m_pViewportRacer; // +0x1C
	float m_scaleX; // +0x20
	float m_scaleY; // +0x24
	float m_scaleZ; // +0x28
};
