#pragma once
#include "SlCameraSubject.h"

class SlAeroplane;

class SlCameraAeroplaneSubject : public SlCameraSubject
{
public:
	~SlCameraAeroplaneSubject();
	SlCameraAeroplaneSubject(SlAeroplane& physics);  // 0x004BEE00
	void Update(float);  // 0x004BEE40

	SlAeroplane* m_pPhysics; // +0x130
};
