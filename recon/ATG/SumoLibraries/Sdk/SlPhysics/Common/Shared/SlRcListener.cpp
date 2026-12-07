// The remote-control listener has no connection on PC: every member is a stub.
#include "SlMemory/Common/SlMemory.h"
#include "SlRcListener.h"

void* SlRcListener::AddGroup(const char*, void*, void (*)(void*), void*, unsigned int)
{
	return 0;
}

void* SlRcListener::FindGroup(const char*, void*, bool)
{
	return 0;
}

void SlRcListener::RemoveGroup(const char*, void*)
{
}

void SlRcListener::AddExposedBool(void*, const char*, int*, unsigned int, unsigned int)
{
}

void SlRcListener::AddExposedInt(void*, const char*, int*, int, int, unsigned int, unsigned int)
{
}

void SlRcListener::AddExposedFloat(void*, const char*, float*, float, float, float, unsigned int, unsigned int)
{
}

void SlRcListener::AddExposedFunction(void*, const char*, void (*)(void*), void*)
{
}

void SlRcListener::AddGap(void*, const char*)
{
}
