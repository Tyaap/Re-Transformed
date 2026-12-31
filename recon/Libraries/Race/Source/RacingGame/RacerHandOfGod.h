#pragma once
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;

class RacerHandOfGod : public ServiceBase
{
public:
	virtual void InitialiseService(); // 0x007BBC70
	virtual void SetServiceObject(void* object); // 0x00609E50
	virtual void UpdateService(float dt); // 0x007BC4D0
	virtual void Render(); // 0x0075B850

	void HandOfGodBoat(float dt);  // 0x007BBFB0
	void HandOfGodCar(float dt);  // 0x007BBD00
	unsigned int TestDrivingWrongWay();  // 0x007BBE30
	void UpdateHandOfGod(float dt);  // 0x007BC0B0
	static int ms_bForceHandOfGodOn;  // 0x00C4BDF8

	void Reset();  // 0x007BBBF0
	RacerHandOfGod();  // 0x007BBC90
	int TestBoatGrounded(float maxSpeed);  // 0x007BBD90
	static int TestBoatInAir(Racer& racer);  // 0x007BBDE0
	static unsigned int TestSurfaceVehicleInAir(Racer& racer);  // 0x007BC030

	Racer* m_pRacer; // +0x14
	float m_groundedTime; // +0x18
	float m_invertedTime; // +0x1C
	float m_wrongWayTime; // +0x20
	float m_resetTrackDist; // +0x24
	float m_wrongWayFlashTime; // +0x28
	int m_enabled; // +0x2C
	int m_wrongWaySignShown; // +0x30
	unsigned int m_drivingWrongWay; // +0x34
	float m_bestTrackDist; // +0x38
	float m_lastTrackDist; // +0x3C
	float m_offLineTime; // +0x40
};
