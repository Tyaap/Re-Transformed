// error core and two string helpers beside them in the image (decomp/_unsorted/sub_008F0000.cpp).
//
// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <string.h>

extern "C"
{
	const char* g_criErr_VersionString;                             // 0x00C57D38
	CriErrCallback g_criErr_Callback;                               // 0x00C57D3C
	int g_criErr_IgnoreWarnings;                                    // 0x00C57D40
	int g_criErr_Errors;                                            // 0x00C57D44
	int g_criErr_Warnings;                                          // 0x00C57D48
	char g_criErr_Message[0x100];                                   // 0x00C57C38
	const char* g_criBase_VersionString;                            // 0x00C57EC8

	struct CriErrName
	{
		int code;
		const char* name;
	};
	extern const CriErrName g_criErr_Names[7] = {
		{ 0, "<No Error>" },
		{ -1, "Some kind of error." },
		{ -2, "Invalid parameter. " },
		{ -3, "Failed to allocate memory." },
		{ -4, "Thread-unsafe function has been executed in parallel." },
		{ -5, "Function not implemented." },
		{ 0, 0 }
	};                              // 0x00A5B380

	void criBaseVersion_ImplantVersionInformation();
	char* criCrw_Strcpy(char* to, unsigned int size, const char* from);
	char* criCrw_Strcat(char* to, unsigned int size, const char* from);
	void criErr_NotifyAll(int level, const char* message, unsigned int a, unsigned int b, void* object);
}

extern "C"
{
	void criErr_SetCallback(CriErrCallback callback)
	{
		criBaseVersion_ImplantVersionInformation();
		g_criErr_VersionString = "\nCRI Error/PCx86 Ver.1.01.00 Build:Mar 12 2009 21:35:34\n\0Append: MSC1400\n";
		g_criErr_Callback = callback;
	}

	// an error (or a warning, level 1) counted and handed to the callback (warnings ignored when
	// asked)
	void criErr_NotifyAll(int level, const char* message, unsigned int a, unsigned int b, void* object)
	{
		criBaseVersion_ImplantVersionInformation();
		if (g_criErr_IgnoreWarnings == 1 && level == 1)
		{
			++g_criErr_Warnings;
			return;
		}
		++g_criErr_Errors;
		if (g_criErr_Callback != 0)
		{
			g_criErr_Callback(message, a, b, object);
		}
	}

	void criErr_Notify(int level, const char* message)
	{
		criErr_NotifyAll(level, message, 0, 0, 0);
	}

	void criErr_Notify1(int level, const char* message, unsigned int a)
	{
		criErr_NotifyAll(level, message, a, 0, 0);
	}

	void criErr_Notify2(int level, const char* message, unsigned int a, unsigned int b)
	{
		criErr_NotifyAll(level, message, a, b, 0);
	}

	// an error code with the name of the error given ("<code>:<name>")
	void criErr_NotifyGeneric(int level, const char* code, int error)
	{
		const char* name = "Unknown Error.";
		for (int i = 0; g_criErr_Names[i].name != 0; ++i)
		{
			if (g_criErr_Names[i].code == error)
			{
				name = g_criErr_Names[i].name;
				break;
			}
		}
		criCrw_Strcpy(g_criErr_Message, 0x100, code);
		criCrw_Strcat(g_criErr_Message, 0x100, ":");
		criCrw_Strcat(g_criErr_Message, 0x100, name);
		criErr_NotifyAll(level, g_criErr_Message, 0, 0, 0);
	}

	void criBaseVersion_ImplantVersionInformation()
	{
		g_criBase_VersionString = "\nCRI Base/PCx86 Ver.2.05.10 Build:Mar 12 2009 21:35:34\n\0Append: MSC1400\n";
	}

	char* criCrw_Strcpy(char* to, unsigned int size, const char* from)
	{
		strcpy_s(to, size, from);
		return to;
	}

	char* criCrw_Strcat(char* to, unsigned int size, const char* from)
	{
		strcat_s(to, size, from);
		return to;
	}
}  // extern "C"
