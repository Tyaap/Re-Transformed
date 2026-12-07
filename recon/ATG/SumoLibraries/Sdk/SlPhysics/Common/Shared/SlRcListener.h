#pragma once
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
// Hand-written. The remote-control (debug tweak) listener: debug variables are exposed to it in
// named groups. The PC build has no remote control: every member is a stub (SlRcListener.cpp) that is empty or returns 0:
// AddGroup        returns 0
// FindGroup       returns 0
// RemoveGroup     empty
// AddGap          empty
// AddExposedBool  empty
// AddExposedInt   empty (DebugExpose_Ignore7)
// AddExposedFloat empty (DebugExpose_Ignore8)
// The connection listener the game exposes its variables to is SlPhysicsManager's.
// Names and parameter lists are the original's (SlRcListener::AddGroup(const char*, void*,
// void (*)(void*), void*, unsigned int), FindGroup(const char*, void*, bool), ...).
class SlBody;

class SlRcListener
{
public:
	char m_pad0[8];
	SlBody* m_pWatchedBody;   // +0x08  the body of the racer made last

	void* AddGroup(const char*, void*, void (*)(void*), void*, unsigned int);
	void* FindGroup(const char*, void*, bool);
	void RemoveGroup(const char*, void*);
	void AddExposedBool(void*, const char*, int*, unsigned int, unsigned int);
	void AddExposedInt(void*, const char*, int*, int, int, unsigned int, unsigned int);
	void AddExposedFloat(void*, const char*, float*, float, float, float, unsigned int, unsigned int);
	void AddExposedFunction(void*, const char*, void (*)(void*), void*);
	void AddGap(void*, const char*);
};
