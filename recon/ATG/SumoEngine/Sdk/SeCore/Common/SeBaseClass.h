#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "SeCallback.h"

class SeAttribute;
class SeMenu;
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

// The empty base that puts every engine object's vtable pointer at offset 0 (header-only).
class SeBaseClassEnsureVTableAtZeroOffset
{
public:
	virtual ~SeBaseClassEnsureVTableAtZeroOffset() {} // 0x004014F0
};

// The root of the engine's object classes: its class name, and the defaults the derived classes keep in their vtables.
class SeBaseClass : public SeBaseClassEnsureVTableAtZeroOffset
{
public:
	// the owner of a pointer is told the object goes: it is deleted and the pointer cleared
	virtual void OnDeleteNotify(SeBaseClass** pointer) // 0x00401540
	{
		if (this != 0)
		{
			delete this;
		}
		*pointer = 0;
	}
	virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {}
	virtual unsigned int GetFileClassSize() const { return 0; }
	virtual int IsANode() { return 0; }
	virtual void OnSeCallback(SeCallback, void*) {} // 0x0079C370
	virtual char *GetClassName() const { return const_cast<char*>("SeBaseClass"); } // 0x00500980
};
