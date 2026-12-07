// CRI MPV: the picture attributes.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "CriApi.h"
#include "CriMpvDecoder.h"

extern "C"
{
	int MPV_GetPicAtr(MpvDecoder* dec, MpvPicAtr* atr)
	{
		if (MPVLIB_CheckHn(dec) != 0)
		{
			return MPVERR_SetCode(0, static_cast<int>(0xFF03020C));
		}
		*atr = dec->m_picAtr;
		if (dec->m_cond.m_cond10 != 0)
		{
			{
				const int width = (atr->m_width + 7) / 8;
				const int height = (atr->m_height + 7) / 8;
				atr->m_macroblockColumns = (width + 0xF) / 0x10;
				atr->m_width = width;
				atr->m_height = height;
				atr->m_macroblockRows = (height + 0xF) / 0x10;
			}
		}
		return 0;
	}
}  // extern "C"
