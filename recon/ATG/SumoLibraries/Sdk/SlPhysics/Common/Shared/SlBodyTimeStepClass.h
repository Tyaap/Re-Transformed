#pragma once

// The time step the physics bodies, the solver and the collision responses are given each update:
// the step in seconds and its inverse (SlPhysicsManager::Update builds one on the stack as
// {dt, 1 / dt}).
class SlBodyTimeStep
{
public:
	float m_timeStep; // +0x0 seconds
	float m_inverseTimeStep; // +0x4
};
