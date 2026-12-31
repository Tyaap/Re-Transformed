#pragma once
#include "SlMaths/Common/SlVector4.h"

class CarPhysics;
namespace SlSimdMath { class SlVector4; }

class CarWeightTransfer
{
public:
	CarWeightTransfer(CarPhysics& car) : m_pCar(&car) {}
	virtual ~CarWeightTransfer() {}
	void Reset();
	void UpdateRestForces();  // 0x004D7880
	void UpdateSuspensionForces();  // 0x004D7970
	void UpdateCalculatedWeight(float inverseTimeStep);  // 0x004D7B60
	float CalcWeight(unsigned int wheel, float longAccel, float latAccel, float height, float offset, float mass);  // 0x004D7F60
	void UpdateSetup();  // 0x004D7490
	void CalcForces(float inverseTimeStep);  // 0x004D76D0

	CarPhysics* m_pCar; // +0x10
	SlSimdMath::SlVector4 m_previousVelocityChange; // +0x20
	float m_smoothedWeights[4]; // +0x30
	unsigned int m_useRestWeights; // +0x40
	float m_restWeights[4]; // +0x44
	float m_maxWeight; // +0x54
	float m_wheelBase; // +0x58
	float m_inverseWheelBase; // +0x5C
	float m_track; // +0x60
	float m_axleDistance[2]; // +0x64
};
