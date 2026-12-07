#pragma once
// Hand-written. The four per-class callbacks every SE_RTTI registration passes (SeCreateObject, SePlacementNew,
// RttiSlRegisterHandler and RttiOnCreateObjectFromFile, each instantiated for a class, e.g. SeInstanceLightNode):
// Each class's m_SE_RTTI definition instantiates them (SeRTTIRegistrations); the instances are kept together.
// Known: the signatures (above); SeCreateObject allocates sizeof(T) at 16-byte alignment (Alloc(size, 0x10, 0, 0)) and
// constructs; SePlacementNew tests the memory for null first; the handler calls the untyped RttiSlRegisterHandler
// with sizeof(T) and the class's SE_RTTI; the hook makes a qualified (non-virtual) call of T::OnCreatedObjectFromFile.
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include "SeCore/Common/SeRTTI.h"

class SeBaseClass;
class SE_RTTI;

// the object is built in 16-aligned memory by placement new.
template <class T>
SeBaseClass* SeCreateObject()
{
	return new (operator new(sizeof(T), 0x10)) T();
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
