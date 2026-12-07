// CRI MPV: the motion compensation outputs.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "CriApi.h"
#include "CriMpvDecoder.h"

extern "C"
{
	void MPVCMC_InitMcOiRt(MpvDecoder* dec)
	{
		dec->m_outputs.m_count = (dec->m_cond.m_cond5 != 0 ? 5 : 0) - 1;
		dec->m_outputs.m_blocks[0].m_stride = dec->m_frame.m_backward.m_chromaStride;
		dec->m_outputs.m_blocks[1].m_stride = dec->m_frame.m_backward.m_chromaStride;
		const int value = dec->m_frame.m_backward.m_lumaStride;
		dec->m_outputs.m_blocks[2].m_stride = value;
		dec->m_outputs.m_blocks[3].m_stride = value;
		dec->m_outputs.m_blocks[4].m_stride = value;
		dec->m_outputs.m_blocks[5].m_stride = value;
	}

	void MPVCMC_SetCcnt(MpvDecoder* dec)
	{
		const int count = (dec->m_cond.m_cond5 != 0 ? 5 : 0) - 1;
		dec->m_mcCount2 = count;
		dec->m_outputs.m_count = count;
	}

	// the motion compensation table of a decoder (the decoder in EAX on the PC): six rows on the
	// buffer at +0xC80, each of 8
	void mpvcmc_InitMcOiTa(MpvDecoder* dec)
	{
		dec->m_mcCount2 = dec->m_cond.m_cond5 != 0 ? 4 : -1;
		dec->m_mcTable[0].m_pointer = dec->m_predictionBuffer0;
		dec->m_mcTable[1].m_pointer = dec->m_predictionBuffer0;
		dec->m_mcTable[2].m_pointer = dec->m_predictionBuffer0;
		dec->m_mcTable[3].m_pointer = dec->m_predictionBuffer0;
		dec->m_mcTable[4].m_pointer = dec->m_predictionBuffer0;
		dec->m_mcTable[5].m_pointer = dec->m_predictionBuffer0;
		dec->m_mcTable[0].m_size = 8;
		dec->m_mcTable[1].m_size = 8;
		dec->m_mcTable[2].m_size = 8;
		dec->m_mcTable[3].m_size = 8;
		dec->m_mcTable[4].m_size = 8;
		dec->m_mcTable[5].m_size = 8;
	}

	// a decoder's block buffers (the decoder in EAX)
	void MPVCMC_InitObj(MpvDecoder* dec)
	{
		mpvcmc_InitMcOiTa(dec);
	}
}  // extern "C"
