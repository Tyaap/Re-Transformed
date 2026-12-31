#pragma once
#include "SlBarrelRollRamp.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMatrix4.h"

class SlBody;
namespace SlSimdMath { class SlVector4; }

class SlBarrelRoll
{
public:
	SlBarrelRoll(SlBody* body);  // 0x004B5010
	void Reset();  // 0x004B5040
	int GetCanTriggerStunt(float fraction) const;  // 0x004B51F0
	// the last (not in the original): the direction pressed, the type but for a drifting plane's
	void Trigger(int type, float duration, float amount, const SlSimdMath::SlVector4* spin, float alternate, int pressedType);  // 0x004B5250
	void Update(float dt, unsigned int moveBody);  // 0x004B53B0
	void OnCollision(const SlSimdMath::SlVector4* normal);  // 0x004B5B60
	void CopyFrom(SlBarrelRoll* other);  // 0x004B5BD0
	void InvalidateCurrentStunt();  // 0x004B5C90
	void ResetNumStunts();  // 0x004B5CE0

	SlSimdMath::SlVector4 m_positionOffset; // +0x0
	SlSimdMath::SlMatrix4 m_rotation; // +0x10
	SlSimdMath::SlVector4 m_spinVelocity; // +0x50
	SlSimdMath::SlVector4 m_sideAxis; // +0x60
	SlSimdMath::SlVector4 m_upAxis; // +0x70
	SlBody* m_pBody; // +0x80
	int m_stuntsInARow; // +0x84
	int m_numStunts; // +0x88
	unsigned int m_axis; // +0x8C
	float m_stuntProgress; // +0x90
	unsigned int m_stuntsCompleted[4]; // +0x94
	float m_stuntDistanceRoll; // +0xA4
	float m_stuntDistanceUp; // +0xA8
	float m_stuntTimeRemaining; // +0xAC
	float m_rollLean; // +0xB0
	float m_pitchLean; // +0xB4
	int m_performingStunt; // +0xB8
	SlBarrelRollRamp m_ramps[3]; // +0xBC
};
