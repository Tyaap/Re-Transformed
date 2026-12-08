#pragma once
// The types of SE_RTTI's constructor: the class id passed by value, and the four per-class callbacks every class
// registers (its factory, placement factory, resource handler and the hook run after loading an object). Guessed: the
// member names (after the SE_RTTI members they are copied to).
#include "SlCore/Common/FnvHashLiteral.h"

// The definitions pass the class name where the id is expected, and SeClassId's constructor builds the id from it.
class SeClassId
{
public:
	SeClassId(const char* name) : m_hash(FnvHashString(name)), m_size(0)
	{
	}

	unsigned int m_hash;        // the class name's hash (SE_RTTI +0x220)
	unsigned int m_size;        // SE_RTTI +0x224 (the constructor taking a size replaces it)
	void** m_pObjectVtable;     // SE_RTTI +0x228
};

class SeBaseClass;

typedef SeBaseClass* (*SeRttiCreateFn)();
typedef SeBaseClass* (*SeRttiPlacementCreateFn)(SeBaseClass* memory);
typedef unsigned int (*SeRttiRegisterHandlerFn)(void* data, unsigned int size, void* context, unsigned int type, void* user);
typedef unsigned int (*SeRttiOnCreateObjectFromFileFn)(SeBaseClass* object);
