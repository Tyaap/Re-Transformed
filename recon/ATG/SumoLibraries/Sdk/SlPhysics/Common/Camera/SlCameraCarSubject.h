#pragma once
#include "SlCameraSubject.h"

class CarPhysics;

class SlCameraCarSubject : public SlCameraSubject
{
public:
	~SlCameraCarSubject();  // 0x004BEFA0
	SlCameraCarSubject(CarPhysics& physics);  // 0x004BE830
	void Update(float);  // 0x004BE870

	CarPhysics* m_pPhysics; // +0x130
};
