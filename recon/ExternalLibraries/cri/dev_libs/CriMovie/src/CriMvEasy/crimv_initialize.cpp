// CRI Movie: the library initialization.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriError/CriError.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/crimv_common.h"

namespace CriMv
{
	// the first initialization starts the player library
	void Initialize(CriError& err)
	{
		err.m_code = 0;
		++cnt_initialize_library;
		if (cnt_initialize_library == 1)
		{
			criMvPly_Initialize();
		}
	}
}
