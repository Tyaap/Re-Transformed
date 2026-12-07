#pragma once
// Hand-written. The types of SE_RTTI's constructor:
// the class id passed by value, and the four per-class callbacks every class registers (its
// factory, placement factory, resource handler and the hook run after loading an object).
// Known: SeClassId is three words passed by value (the class name's FNV-1 hash, a word set to 0
// at start-up, and a third left unset); the callbacks' types (the original's
// constructor symbol; the template instances are in SeRttiTemplates.h). Guessed: the member names (after the SE_RTTI members they are copied to).
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"

// The definitions pass the class name where the id is expected: the conversion builds the id in the
// argument slot (hash and size only), where an explicit temporary would be copied whole.
class SeClassId
{
public:
	SeClassId(const char* name) : m_hash(FnvHashString(name)), m_size(0)
	{
	}

	unsigned int m_hash;        // the class name's hash (SE_RTTI +0x220)
	unsigned int m_size;        // SE_RTTI +0x224 (the constructor taking a size replaces it)
	void** m_pObjectVtable;     // SE_RTTI +0x228 (left unset by the dynamic initializers)
};

class SeBaseClass;

typedef SeBaseClass* (*SeRttiCreateFn)();
typedef SeBaseClass* (*SeRttiPlacementCreateFn)(SeBaseClass* memory);
typedef unsigned int (*SeRttiRegisterHandlerFn)(void* data, unsigned int size, void* context, unsigned int type, void* user);
typedef unsigned int (*SeRttiOnCreateObjectFromFileFn)(SeBaseClass* object);
