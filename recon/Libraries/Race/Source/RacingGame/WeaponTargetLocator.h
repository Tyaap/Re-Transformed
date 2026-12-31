#pragma once
#include "WeaponTargetLocatorTypes.h"

namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

class WeaponTargetLocator
{
public:
	// one target being aimed at; Guessed: the members' names
	struct Reticule
	{
		WeaponTarget* m_pTarget;
		float m_time;
	};

	virtual ~WeaponTargetLocator(); // 0x00814AD0

	void DestroyBody();  // 0x008147B0
	bool IsPointInFOV(const SlSimdMath::SlVector4& point);  // 0x008147C0
	void Reset();  // 0x00814B10
	bool IsCarInFront(Racer* racer);  // 0x00814BC0
	void CalculateFOVPlanes();  // 0x00814C50
	void GetWeaponTransform(SlSimdMath::SlMatrix4& transform);  // 0x00814E40
	WeaponTargetLocator();  // 0x00814EC0
	WeaponTarget* UpdatePotentialTargets();  // 0x00814F70
	void UpdateTargetLocator(float);  // 0x008151C0

	const WeaponTargetLocatorSetup* m_pSetup; // +0x10
	int m_planesBuilt; // +0x14
	SlSimdMath::SlVector4 m_planes[4]; // +0x20
	Racer* m_pRacer; // +0x60
	float m_unknown64; // +0x64
	SlSimdMath::SlVector4 m_muzzleOffset; // +0x70
	int m_fireHeld; // +0x80
	float m_rangeScale; // +0x84
	float m_range; // +0x88
	WeaponTarget m_targets[10]; // +0x90
	WeaponTarget* m_pTargetSlots[10]; // +0x270
	Reticule m_reticules[4]; // +0x298 (only the first is used)
	unsigned int m_numReticules; // +0x2B8  Guessed: the name.
	int m_maxReticules; // +0x2BC  Guessed: the name.
	int m_numCandidates; // +0x2C0
	int m_targetsStale; // +0x2C4
};
