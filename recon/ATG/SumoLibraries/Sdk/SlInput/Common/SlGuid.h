#pragma once
// Hand-written: a GUID that starts cleared. SlInputDevice keeps the instance GUID it was made for
// (+0x56C); its constructor calls a 16-byte clearing constructor for it, so
// the member is a GUID with a constructor rather than a plain GUID.
// Guessed: the name. Not verified against the running game.
#include <guiddef.h>
#include <string.h>

struct SlGuid : public GUID
{
	SlGuid()
	{
		Data1 = 0;
		Data2 = 0;
		Data3 = 0;
		memset(Data4, 0, sizeof(Data4));
	}
	~SlGuid();  // 0x0075B850 (folded empty body; called by ~SlInputDevice)

	SlGuid& operator=(const GUID& other)
	{
		static_cast<GUID&>(*this) = other;
		return *this;
	}
};
