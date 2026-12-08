#pragma once
// The four per-class callbacks every SE_RTTI registration passes (SeCreateObject, SePlacementNew, RttiSlRegisterHandler
// and RttiOnCreateObjectFromFile, each instantiated for a class, e.g. SeInstanceLightNode): Each class's m_SE_RTTI
// definition instantiates them (SeRTTIRegistrations); the instances are kept together.
#include "SlMemory/Common/SlMemory.h"
#include "SeRTTI.h"
#include <new>

class SeBaseClass;

// the object is built in 16-aligned memory by placement new.
template <class T>
SeBaseClass* SeCreateObject()
{
	return new (operator new(sizeof(T), 16)) T();
}

template <class T>
SeBaseClass* SePlacementNew(SeBaseClass* memory)
{
	return new (memory) T();
}

template <class T>
unsigned int RttiSlRegisterHandler(void* data, unsigned int dataSize, void* context, unsigned int type, void* user)
{
	return RttiSlRegisterHandler(data, dataSize, context, type, user, sizeof(T), &T::m_SE_RTTI);
}

template <class T>
unsigned int RttiOnCreateObjectFromFile(SeBaseClass* object)
{
	return static_cast<T*>(object)->T::OnCreatedObjectFromFile();
}
