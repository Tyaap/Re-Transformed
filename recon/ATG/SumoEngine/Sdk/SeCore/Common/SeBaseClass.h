#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeCallback.h"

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

// The root of the engine's object classes: its class name, and the defaults the derived classes keep in
// their vtables. Header-only: on the Wii U its vtable (0x10000024, after SeBaseClassEnsureVTableAtZeroOffset's),
// destructor and members are weak copies after their first user, RaceApp.cpp (0x0201A8EC..0x0201A974);
// the PC folds the bodies (the empty 0x0079C370, the zero return 0x0045FC10).
class SeBaseClass : public SeBaseClassEnsureVTableAtZeroOffset
{
public:
    // the owner of a pointer is told the object goes: it is deleted and the pointer cleared
    virtual void OnDeleteNotify(SeBaseClass **pointer) // 0x00401540
    {
        if (this != 0)
        {
            delete this;
        }
        *pointer = 0;
    }
    virtual void OnRegisterAttributes(SeAttribute *, SeMenu *) {}
    virtual unsigned int GetFileClassSize() const { return 0; }
    virtual int IsANode() { return 0; }
    virtual void OnSeCallback(SeCallback, void *) {} // 0x0079C370
    virtual char *GetClassName() const { return const_cast<char*>("SeBaseClass"); } // 0x00500980
};
