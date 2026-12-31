#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "SlCarSetup.h"

class CarPhysics;

class CarInAir
{
public:
	CarInAir(CarPhysics& car);  // 0x004C2CB0
	virtual ~CarInAir();  // 0x004C2D20
	void Reset();
	void UpdateVelocity(float dt)
	{
		ApplyDampen(dt);
		ApplyAfterTouch(dt, ApplyOrientate(dt));
		m_allowOrientate[0] = 1;
		m_allowOrientate[1] = 1;
		m_allowAfterTouch = 1;
	}
	void InitialiseAsInAir();  // 0x004C2D70
	void CalcForces(float dt);  // 0x004C2D90
	void ApplyAfterTouch(float dt, float stabilised);  // 0x004C2E70
	float ApplyOrientate(float dt);  // 0x004C3470
	void ApplyDampen(float dt);  // 0x004C4590

	CarInAirSetup* m_pSetup; // +0x10
	CarPhysics* m_pCar; // +0x14
	SlSimdMath::SlMatrix4 m_orientation; // +0x20
	int m_justLeftGround; // +0x60
	int m_allowOrientate[2]; // +0x64
	int m_allowAfterTouch; // +0x6C
	int m_orientateState; // +0x70
	float m_groundTimer; // +0x74
	float m_wheelContactTimer; // +0x78
	float m_airTime; // +0x7C
	float m_afterTouch[2]; // +0x80
};
