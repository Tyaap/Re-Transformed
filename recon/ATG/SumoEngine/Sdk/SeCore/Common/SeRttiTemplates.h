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

// A class's registration (its m_SE_RTTI): named after the class, with its parent's registration and size, the pointer to
// the manager that owns its objects and the callbacks above. The null pointer to the class picks the constructor for its
// kind (a manager, a node or neither).
#define SE_RTTI_DEFINE_MANAGED(Class, Parent, ppManager) \
	SE_RTTI Class::m_SE_RTTI(#Class, &Parent::m_SE_RTTI, #Class, ppManager, sizeof(Class), sizeof(Parent), 0, \
		static_cast<Class*>(0), &SeCreateObject<Class>, &SePlacementNew<Class>, &RttiSlRegisterHandler<Class>, \
		&RttiOnCreateObjectFromFile<Class>)

// the class's manager is Manager's singleton (a manager is its own)
#define SE_RTTI_DEFINE(Class, Parent, Manager) \
	SE_RTTI_DEFINE_MANAGED(Class, Parent, reinterpret_cast<SeManagerBase**>(&Manager::ms_pSE_RTTI_SINGLETON))

// no manager owns the class's objects
#define SE_RTTI_DEFINE_UNMANAGED(Class, Parent) SE_RTTI_DEFINE_MANAGED(Class, Parent, 0)
