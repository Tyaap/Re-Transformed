#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"
#include "WeaponType.h"
#include "WeaponSurfaceTypes.h"

class Racer;
namespace SlSimdMath { class SlVector4; }

class WeaponLaunchProperties
{
public:
	// m_flags. Guessed: the names.
	enum
	{
		kLaunchFlag_Default = 1,
		kLaunchFlag_FirstPlace = 2,  // set by the first place attack, never read
		kLaunchFlagBit_NoLauncher = 2,
		kLaunchFlag_NoLauncher = 1 << kLaunchFlagBit_NoLauncher,  // not by a racer's launcher: no owner needed, no hand detonating
		kLaunchFlag_HasDirection = 8  // m_direction is the owner's
	};

	static SlSimdMath::SlVec ms_DefaultPosition;
	WeaponLaunchProperties& operator=(const WeaponLaunchProperties& other);  // 0x006CC640
	WeaponLaunchProperties();  // 0x006B1F40

	WeaponType m_type; // +0x0
	Racer* m_pRacer; // +0x4
	Racer* m_pTarget; // +0x8
	int m_targetIndex; // +0xC
	WeaponSurfaceTypes m_surface; // +0x10
	int m_launcher; // +0x14
	float m_fireDelay; // +0x18
	SlSimdMath::SlVector4 m_position; // +0x20
	SlSimdMath::SlVector4 m_direction; // +0x30
	SlSimdMath::SlVector4 m_direction2; // +0x40
	int m_alternate; // +0x50
	SlSimdMath::SlVector4 m_vectorA; // +0x60
	SlSimdMath::SlVector4 m_vectorB; // +0x70
	SlSimdMath::SlVector4 m_targetPosition; // +0x80
	unsigned int m_flags; // +0x90
	Racer* m_pOther; // +0x94
	int m_variant; // +0x98
	int m_shots; // +0x9C
	int m_launchGroup; // +0xA0
	unsigned int m_ignoreMask; // +0xA4
};
