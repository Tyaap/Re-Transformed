// CRI Movie: the library state shared by the players.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriError/CriError.h"
#include "crimv_common.h"

namespace CriMv
{
	char ErrorMessage[0x100];  // 0x00C57D50
	CriError ErrorContainer;  // 0x00C57E50
	int cnt_initialize_library;  // 0x00C57E54

	// the last finalization stops it
	void Finalize(CriError& err)
	{
		err.m_code = 0;
		--cnt_initialize_library;
		if (cnt_initialize_library == 0)
		{
			criMvPly_Finalize();
		}
	}

	bool IsLibraryInitialized()
	{
		return cnt_initialize_library != 0;
	}
}
