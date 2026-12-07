// CRI M2V: the decoder's interface (calls through its table).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"

// the version banner, kept as data (no code reads it). Name Guessed
extern "C" const char g_m2v_BuildString[] = "\nCRI M2V/PCx86 Ver.2.060 Build:Mar 19 2009 16:01:16\n\0Append: MSC1400\n"; // 0x00A5CCE8

extern "C"
{
	extern MpvM2vInterface g_mpvm2v_Interface;                              // 0x00FDCE80

	// the MPEG-2 decoder's interface (0x00FDCE80), when the library has one
	void* M2V_IsSetup()
	{
		return g_mpvm2v_Interface.m_setup;
	}

	void mpvm2v_Call2C(int alignment, void* work, int size)
	{
		if (g_mpvm2v_Interface.m_init != 0)
		{
			g_mpvm2v_Interface.m_init(alignment, work, size);
		}
	}

	void mpvm2v_Call28()
	{
		if (g_mpvm2v_Interface.m_finish != 0)
		{
			g_mpvm2v_Interface.m_finish();
		}
	}

	void* mpvm2v_Call20(MpvMulti* multi)
	{
		if (g_mpvm2v_Interface.m_create != 0)
		{
			return g_mpvm2v_Interface.m_create(multi);
		}
		return 0;
	}

	void mpvm2v_Call1C(void* m2v)
	{
		if (g_mpvm2v_Interface.m_destroy != 0)
		{
			g_mpvm2v_Interface.m_destroy(m2v);
		}
	}

	void mpvm2v_Call08(void* m2v, int condition, int value)
	{
		if (g_mpvm2v_Interface.m_setCond != 0)
		{
			g_mpvm2v_Interface.m_setCond(m2v, condition, value);
		}
	}

	void mpvm2v_Call00(void* m2v, SJ sj, MpvFrame* frame)
	{
		if (g_mpvm2v_Interface.m_decodeFrame != 0)
		{
			g_mpvm2v_Interface.m_decodeFrame(m2v, sj, frame);
		}
	}

	void M2V_SetUsrSj(void* m2v, int index, SJ sj, MpvUserDataFn callback, unsigned int context)
	{
		if (g_mpvm2v_Interface.m_setUsrSj != 0)
		{
			g_mpvm2v_Interface.m_setUsrSj(m2v, index, sj, callback, context);
		}
	}

	void M2V_SetPicUsrBuf(void* m2v, void* buffer, int size)
	{
		if (g_mpvm2v_Interface.m_setPicUsrBuf != 0)
		{
			g_mpvm2v_Interface.m_setPicUsrBuf(m2v, buffer, size);
		}
	}

	void M2V_GetPicUsr(void* m2v, int index, int* size)
	{
		if (g_mpvm2v_Interface.m_getPicUsr != 0)
		{
			g_mpvm2v_Interface.m_getPicUsr(m2v, index, size);
		}
	}

	int M2V_DecodePicAtr(void* m2v, SJ sj)
	{
		if (g_mpvm2v_Interface.m_decodePicAtr != 0)
		{
			return g_mpvm2v_Interface.m_decodePicAtr(m2v, sj);
		}
		return 0;
	}

	void M2V_GetPicAtr(void* m2v, MpvPicAtr* atr)
	{
		if (g_mpvm2v_Interface.m_getPicAtr != 0)
		{
			g_mpvm2v_Interface.m_getPicAtr(m2v, atr);
		}
	}

	void M2V_GetBitRate(void* m2v, int* frameRateCode)
	{
		if (g_mpvm2v_Interface.m_getBitRate != 0)
		{
			g_mpvm2v_Interface.m_getBitRate(m2v, frameRateCode);
		}
	}

	void M2V_GetVbvBufSiz(void* m2v, int* bitRate, int* vbvDelay, int* vbvBufferSize)
	{
		if (g_mpvm2v_Interface.m_getVbvBufSiz != 0)
		{
			g_mpvm2v_Interface.m_getVbvBufSiz(m2v, bitRate, vbvDelay, vbvBufferSize);
		}
	}

	void M2V_GetLinkFlg(void* m2v, int* closedGop, int* brokenLink)
	{
		if (g_mpvm2v_Interface.m_getLinkFlg != 0)
		{
			g_mpvm2v_Interface.m_getLinkFlg(m2v, closedGop, brokenLink);
		}
	}

	// the interface's fourth entry, given the decoder's M2V handle (mpvm2v_Reset's only use)
	void mpvm2v_Call0C(void* m2v)
	{
		if (g_mpvm2v_Interface.m_reset != 0)
		{
			g_mpvm2v_Interface.m_reset(m2v);
		}
	}
}  // extern "C"
