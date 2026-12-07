// CRI MPV: a picture decoded into a frame.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "CriApi.h"
#include "CriMpvDecoder.h"
void mpvlib_SetTargetPicture(MpvDecoder* dec);    // 0x00910750

extern "C"
{
	void MPVCMC_InitMcOiRt(MpvDecoder* dec);
	void MPVCMC_SetCcnt(MpvDecoder* dec);
	void MPVCDEC_StartFrame(MpvDecoder* dec);
	void MPVBDEC_StartFrame(MpvDecoder* dec);

	// nothing to set up or free for frames in this version
	void MPVFRM_Init()
	{
	}

	// a picture decoded from the joint into the frame given: its attributes, the macroblocks decoded
	// and the errors
	int MPV_DecodeFrmSj(MpvDecoder* dec, SJ sj, MpvFrame* frame)
	{
		if (MPVLIB_CheckHn(dec) != 0)
		{
			return MPVERR_SetCode(0, static_cast<int>(0xFF030209));
		}
		if (dec->m_codec == 2)
		{
			return mpvm2v_DecodeFrame(dec, sj, frame);
		}
		const int decoded = dec->m_error.m_decoded;
		const int errors = dec->m_error.m_errors;
		dec->m_frame = *frame;
		mpvlib_SetTargetPicture(dec);
		MPVCMC_InitMcOiRt(dec);
		MPVCMC_SetCcnt(dec);
		MPVCDEC_StartFrame(dec);
		MPVBDEC_StartFrame(dec);
		const int result = MPVSL_DecPicture(dec, sj);
		MPVUMC_EndOfFrame(dec);
		MpvPicAtr* const atr = frame->m_picAtr;
		*atr = dec->m_picAtr;
		if (dec->m_cond.m_cond10 != 0)
		{
			atr->m_width = (dec->m_picAtr.m_width + 7) / 8;
			atr->m_height = (dec->m_picAtr.m_height + 7) / 8;
			atr->m_macroblockColumns = (dec->m_picAtr.m_width + 0xF) / 0x10;
			atr->m_macroblockRows = (dec->m_picAtr.m_height + 0xF) / 0x10;
		}
		frame->m_decoded = dec->m_error.m_decoded - decoded;
		frame->m_errors = dec->m_error.m_errors - errors;
		frame->m_slices = dec->m_frame.m_slices;
		return result;
	}

	// the decoding marked as aborted: an MPEG-2 stream is reset and the worker threads told to stop
	void MPV_RequestAbort(MpvDecoder* dec)
	{
		if (MPVLIB_CheckHn(dec) != 0)
		{
			MPVERR_SetCode(0, 0xFF030211);
			return;
		}
		dec->m_aborted = 1;
		if (dec->m_codec == 2)
		{
			mpvm2v_Reset(dec);
		}
		MpvMulti* const multi = dec->m_multi;
		if (multi != 0)
		{
			MPVMULTI_RequestStop(multi);
		}
	}
}  // extern "C"
