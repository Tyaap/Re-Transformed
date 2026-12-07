// CRI ERR: the error callback.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

// the version banner, kept as data (no code reads it). Name Guessed
extern "C" const char g_criErr_BuildString[] = "\nCRI ERR/PCx86 Ver.1.01 Build:Mar 19 2009 16:00:56\n\0Append: MSC1400\n"; // 0x00A5F0B0

extern "C"
{
	typedef void (*CricrsErrorFn)(void* object, const char* message);

	void* g_cricrs_ErrorObject;                                     // 0x00E98E70
	int g_cricrs_ErrorOff;                                          // 0x00E98E74
	void cricrs_IgnoreError(void* object, const char* message);
	// the error callback (by default errors are ignored)
	CricrsErrorFn g_cricrs_ErrorFunc = &cricrs_IgnoreError;                // 0x00BBEF50
	const char* g_cricrs_VersionString;                             // 0x00E98E78
}

extern "C"
{
	// the default error callback: nothing (folded into the shared empty function, 0x0075B850)
	void cricrs_IgnoreError(void*, const char*)
	{
	}

	void CRIERR_CallErr(const char* message)
	{
		if (g_cricrs_ErrorOff != -1)
		{
			g_cricrs_ErrorFunc(g_cricrs_ErrorObject, message);
		}
	}
}  // extern "C"
