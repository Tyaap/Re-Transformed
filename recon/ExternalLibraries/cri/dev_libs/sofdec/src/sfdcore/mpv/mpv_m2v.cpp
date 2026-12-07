// CRI MPV: the MPV handle's MPEG-2 decoder, through the M2V interface table (the decoder itself is in
// sfdcore/m2v).
//
// Every name is a descriptive guess, as are the
// parameter lists.
#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <string.h>

extern "C"
{
	void* M2V_IsSetup();
	void mpvm2v_Call2C(int alignment, void* work, int size);
	void mpvm2v_Call28();
	void* mpvm2v_Call20(MpvMulti* multi);
	void mpvm2v_Call00(void* m2v, SJ sj, MpvFrame* frame);
	void M2V_SetUsrSj(void* m2v, int index, SJ sj, MpvUserDataFn callback, unsigned int context);
	void M2V_SetPicUsrBuf(void* m2v, void* buffer, int size);
	void M2V_GetPicUsr(void* m2v, int index, int* size);
	int M2V_DecodePicAtr(void* m2v, SJ sj);
	void M2V_GetPicAtr(void* m2v, MpvPicAtr* atr);
	void M2V_GetBitRate(void* m2v, int* frameRateCode);
	void M2V_GetVbvBufSiz(void* m2v, int* bitRate, int* vbvDelay, int* vbvBufferSize);
	void M2V_GetLinkFlg(void* m2v, int* closedGop, int* brokenLink);
	void mpvm2v_Call0C(void* m2v);
	MpvM2vInterface g_mpvm2v_Interface;                                     // 0x00FDCE80
	unsigned char g_mpvm2v_Work[0x100080];                                  // 0x00CF7A18
}

extern "C"
{
	void mpvm2v_Init()
	{
		mpvm2v_Call2C(0x80, g_mpvm2v_Work, 0x100080);
	}

	void mpvm2v_Finish()
	{
		mpvm2v_Call28();
	}

	void* mpvm2v_Create(MpvDecoder* dec)
	{
		return mpvm2v_Call20(dec->m_multi);
	}

	void MPVM2V_Destroy(MpvDecoder* dec)
	{
		mpvm2v_Call1C(dec->m_m2v);
	}

	void MPVM2V_SetCond(MpvDecoder* dec, int condition, int value)
	{
		if (dec == 0)
		{
			mpvm2v_Call08(0, condition, value);
			return;
		}
		mpvm2v_Call08(dec->m_m2v, condition, value);
	}

	// the MPEG-2 decoder's picture attributes copied into the handle
	void mpvm2v_CopyPicAtr(MpvDecoder* dec)
	{
		void* const m2v = dec->m_m2v;
		MpvPicAtr atr;
		int frameRateCode;
		int bitRate;
		int vbvDelay;
		int closedGop;
		int vbvBufferSize;
		int brokenLink;
		M2V_GetPicAtr(m2v, &atr);
		M2V_GetBitRate(m2v, &frameRateCode);
		M2V_GetVbvBufSiz(m2v, &bitRate, &vbvDelay, &vbvBufferSize);
		M2V_GetLinkFlg(m2v, &closedGop, &brokenLink);
		dec->m_frameRateCode = frameRateCode;
		dec->m_picAtr = atr;
		dec->m_bitRate = bitRate / 0x800;
		dec->m_closedGop = closedGop;
		dec->m_vbvDelay = vbvDelay;
		dec->m_brokenLink = brokenLink;
	}

	int mpvm2v_DecodeFrame(MpvDecoder* dec, SJ sj, MpvFrame* frame)
	{
		if (M2V_IsSetup() != 0 && dec->m_picAtr.m_useMpeg2Decoder == 1)
		{
			mpvm2v_Call00(dec->m_m2v, sj, frame);
			return 0;
		}
		return -1;
	}

	void mpvm2v_Reset(MpvDecoder* dec)
	{
		if (M2V_IsSetup() != 0 && dec->m_m2v != 0)
		{
			mpvm2v_Call0C(dec->m_m2v);
		}
	}

	// the MPEG-2 decoder given the handle's user buffers and the picture's header from the joint
	int MPVM2V_DecodePicAtr(MpvDecoder* dec, SJ sj)
	{
		if (M2V_IsSetup() == 0)
		{
			return -1;
		}
		void* const m2v = dec->m_m2v;
		for (int i = 0; i < 4; ++i)
		{
			M2V_SetUsrSj(m2v, i, dec->m_userData[i].m_stream, dec->m_userData[i].m_callback, dec->m_userData[i].m_context);
		}
		M2V_SetPicUsrBuf(m2v, dec->m_picUserBuffer, dec->m_picUserBufferSize);
		if (M2V_DecodePicAtr(m2v, sj) != 0)
		{
			return -2;
		}
		M2V_GetPicUsr(m2v, 0, &dec->m_picUserSize);
		mpvm2v_CopyPicAtr(dec);
		return 0;
	}
}  // extern "C"

extern "C"
{
}  // extern "C"
