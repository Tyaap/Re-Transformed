#pragma once
#include "cFrontEndScene.h"

class cWarpGate : public cFrontEndScene
{
public:
	virtual ~cWarpGate(); // 0x007565D0
	virtual void PreUpdate() override; // 0x00754DE0
	virtual void Update() override; // 0x00754DE0
	virtual void PostUpdate() override; // 0x00754DE0
	virtual void Finish() override; // 0x008BF460

	cWarpGate();  // 0x008BF430
};
