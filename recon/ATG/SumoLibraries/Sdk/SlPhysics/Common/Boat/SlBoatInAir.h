#pragma once
#include "SlMaths/Common/SlMatrix4.h"

class BoatInAirSetup;
class BoatPhysics;
namespace SlSimdMath { class SlVector4; }

class BoatInAir
{
public:
	// Guessed: the names (behaviour). The boat against the water, in m_state / m_previousState.
	enum eState
	{
		kState_Submerged = 0,
		kState_OnWater = 1,
		kState_Airborne = 2,
		kState_Collision = 3
	};

	void Reset();  // 0x004D14B0
	void SetState(int state);  // 0x004D1510
	void UpdateTimers(float dt);  // 0x004D1570
	void ApplyDragAndDownforce();  // 0x004D16B0
	void ApplyForwardForcePreserve();  // 0x004D19C0
	void UpdateVelocity(float dt);  // 0x004D1C10
	void CalculateOrientMatrices();  // 0x004D1D90
	void UpdateAftertouchPitch(float dt, const SlSimdMath::SlMatrix4& orient, SlSimdMath::SlVector4& angularVelocity);  // 0x004D1F60
	void UpdateAftertouchYaw(float dt, const SlSimdMath::SlMatrix4&, SlSimdMath::SlVector4& angularVelocity);  // 0x004D2200
	void UpdateAftertouchRoll(float dt, const SlSimdMath::SlMatrix4& orient, SlSimdMath::SlVector4& angularVelocity);  // 0x004D2430
	explicit BoatInAir(BoatPhysics* boat) : m_pBoat(boat) { Reset(); }

	BoatPhysics* m_pBoat; // +0x0
	const BoatInAirSetup* m_pSetup; // +0x4
	SlSimdMath::SlMatrix4 m_orient; // +0x10
	int m_state; // +0x50
	int m_previousState; // +0x54
	float m_airborneTime; // +0x58
	float m_collisionTime; // +0x5C
	float m_onWaterTime; // +0x60
	float m_submergedTime; // +0x64
	float m_lastAirborneTime; // +0x68
	float m_lastOnWaterTime; // +0x6C
	float m_lastSubmergedTime; // +0x70
	float m_lastCollisionTime; // +0x74
	float m_collisionTimer; // +0x78
};
