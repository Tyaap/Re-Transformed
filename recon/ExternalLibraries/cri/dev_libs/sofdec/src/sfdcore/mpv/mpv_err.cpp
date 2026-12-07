// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists.
//
// An error record: the callback, its object, the last code. The library's is at 0x00CDC224, a
// handle's at +0x14DC.
#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <mmintrin.h>
#include <math.h>
#include <string.h>

extern "C"
{
	void mpverr_InitRecord(MpvErrorRecord* record);

	MpvErrorRecord g_mpverr_Record;                                 // 0x00CDC224
}

extern "C"
{
	void mpverr_SetCodeSub(MpvErrorRecord* record, int code)
	{
		record->m_code = code;
		if (code != 0 && record->m_callback != 0)
		{
			record->m_callback(record->m_object, code);
		}
	}

	void MPVERR_Init()
	{
		mpverr_InitRecord(&g_mpverr_Record);
	}

	// the code kept on the handle (or the library) and handed to its callback; the code
	int MPVERR_SetCode(MpvDecoder* dec, int code)
	{
		MpvErrorRecord* record = &g_mpverr_Record;
		if (dec != 0)
		{
			record = &dec->m_error;
		}
		mpverr_SetCodeSub(record, code);
		return code;
	}

	int MPV_SetErrFunc(MpvDecoder* dec, MpvErrorFn callback, void* object)
	{
		if (dec == 0)
		{
			g_mpverr_Record.m_callback = callback;
			g_mpverr_Record.m_object = object;
			return 0;
		}
		if (MPVLIB_CheckHn(dec) != 0)
		{
			return MPVERR_SetCode(0, static_cast<int>(0xFF030203));
		}
		dec->m_error.m_callback = callback;
		dec->m_error.m_object = object;
		return 0;
	}
}  // extern "C"

extern "C"
{
	void mpverr_InitRecord(MpvErrorRecord* record)
	{
		record->m_callback = 0;
		record->m_object = 0;
		record->m_code = 0;
		record->m_decoded = 0;
		record->m_errors = 0;
	}
}  // extern "C"
