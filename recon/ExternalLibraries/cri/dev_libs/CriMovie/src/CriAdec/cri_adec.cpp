// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists.
//
// The ADX decoder (0x104 bytes): the heap, the input ended (+0x8), the status (+0xC: 1 waiting
// for the header, 2 decoding, 3 ended), the input joint (+0x10), the output joints (+0x14, one
// per channel), the ADX header (+0x18 .. +0x8B: +0x1D the channels, +0x20 the rate, +0x24 the
// samples, +0x2C the cutoff, +0x2E / +0x3E the delay values), the decoder core (+0x8C), float
// output (+0xF8), a sample's size (+0xFC), the samples decoded (+0x100).
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriAdxDec/CriAdx.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriUsf/CriUsfHeader.h"
#include <string.h>

extern "C"
{
	const char* g_criAdec_VersionString;                            // 0x00CDC9FC

	void criadec_execute_prep(CriAdec* adec);
	void criadec_execute_exec(CriAdec* adec);
}

extern "C"
{
	void criAdec_Initialize()
	{
		g_criAdec_VersionString = "\ncriAdec/PCx86 Ver.1.06 Build:Mar 20 2009 19:32:58\n\0Append: MSC1400\n";
	}

	void criAdec_Destroy(CriAdec* adec)
	{
		if (adec != 0)
		{
			_criheap_struct* const heap = adec->m_heap;
			if (adec->m_outputs != 0)
			{
				criHeap_Free(heap, adec->m_outputs);
			}
			criHeap_Free(heap, adec);
		}
	}

	// nothing in this version (the ADX codec is the only one)
	void criAdec_AttachAdxCodec(CriAdec* adec)
	{
	}

	void criAdec_SetInputSj(CriAdec* adec, CriSjObject* sj)
	{
		adec->m_input = sj;
	}

	// an output joint (one per channel; 2.68 cri_adec order, the callgraph match criSj_CreateNamedRingBuffer was
	// wrong)
	void criAdec_SetOutputSj(CriAdec* adec, int channel, CriSjObject* sj)
	{
		adec->m_outputs[channel] = sj;
	}

	// waiting for the header, the input not ended
	void criAdec_Start(CriAdec* adec)
	{
		adec->m_status = 1;
		adec->m_inputEnded = 0;
	}

	// stopped: back to the idle status
	void criAdec_Stop(CriAdec* adec)
	{
		adec->m_status = 0;
	}

	int criAdec_GetStatus(const CriAdec* adec)
	{
		return adec->m_status;
	}

	// the ADX header from the input (other chunks dropped) and the decoder core set up for it
	void criadec_execute_prep(CriAdec* adec)
	{
		CriSjObject* const sj = adec->m_input;
		CriAdxDecCore* const core = &adec->m_core;
		CriSjObject* const input = sj;
		CriSjChunk chunk;
		criSj_GetChunk(sj, 1, -1, &chunk);
		if (chunk.m_size != 0)
		{
			CriUsfHeader header;
			criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header);
			if (header.m_type != 0)
			{
				criSj_PutChunk(sj, 0, &chunk);
				return;
			}
			int size;
			const unsigned char* const contents = criUsfCmn_GetContents(chunk.m_data, chunk.m_size, &size);
			CriAdxHeader* const info = &adec->m_header;
			criAdxDec_DecodeHeader(contents, static_cast<unsigned int>(size), info);
			criAdxDecCore_Reset(core);
			criAdxDecCore_SetNumChan(core, info->m_channels);
			criAdxDecCore_SetEncryptionKey(core, 0, 0, 0);
			criAdxDecCore_SetCutoffFreqency(core, info->m_cutoff, info->m_rate);
			for (unsigned int i = 0; i < static_cast<unsigned int>(info->m_channels); ++i)
			{
				criAdxDecCore_SetDlyVal(core, i, info->m_delayFirst[i], info->m_delaySecond[i]);
			}
			criSj_PutChunk(input, 0, &chunk);
			adec->m_samplesDecoded = 0;
			adec->m_status = 2;
		}
	}

	// one chunk of ADX blocks decoded into the channels' output joints (waiting until each has room
	// for all its samples); the end mark (0x8001) ends the decoding
	void criadec_execute_exec(CriAdec* adec)
	{
		CriSjObject* const input = adec->m_input;
		CriSjObject** const outputs = adec->m_outputs;
		const unsigned int channels = static_cast<unsigned int>(adec->m_header.m_channels);
		unsigned int samples = 0;
		CriSjChunk chunk;
		criSj_GetChunk(input, 1, -1, &chunk);
		if (chunk.m_size == 0)
		{
			return;
		}
		CriUsfHeader header;
		criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header);
		if (header.m_type != 0)
		{
			criSj_PutChunk(input, 0, &chunk);
			return;
		}
		int contentsSize;
		const unsigned char* const data = criUsfCmn_GetContents(chunk.m_data, chunk.m_size, &contentsSize);
		const unsigned int size = static_cast<unsigned int>(contentsSize);
		if (static_cast<unsigned short>(data[0] << 8 | data[1]) == 0x8001)
		{
			criSj_PutChunk(input, 0, &chunk);
			adec->m_status = 1;
			return;
		}
		const unsigned int needed = size / 0x12 / channels * adec->m_sampleSize * 0x20;
		for (unsigned int i = 0; i < channels; ++i)
		{
			if (static_cast<unsigned int>(criSj_GetTotalSize(outputs[i], 0)) < needed)
			{
				criSj_UngetChunk(input, 1, &chunk);
				return;
			}
		}
		// each channel's room: its joint's bytes, written as 16-bit or float samples
		CriSjChunk room[8];
		short* buffers[8];
		float* floats[8];
		for (unsigned int i = 0; i < channels; ++i)
		{
			criSj_GetChunk(outputs[i], 0, needed, &room[i]);
			samples = room[i].m_size;
			if (samples < needed)
			{
				criSj_UngetChunk(outputs[i], 0, &room[i]);
				criSj_UngetChunk(input, 1, &chunk);
				return;
			}
			buffers[i] = reinterpret_cast<short*>(room[i].m_data);
			floats[i] = reinterpret_cast<float*>(room[i].m_data);
			samples /= adec->m_sampleSize;
		}
		int used;
		if (adec->m_floatOutput == 0)
		{
			samples = criAdxDecCore_DecodeSint16(&adec->m_core, samples, data, size, &used, channels, buffers, samples);
		}
		else
		{
			samples = criAdxDecCore_DecodeFloat32(&adec->m_core, samples, data, size, &used, channels, floats, samples);
		}
		const unsigned int left = adec->m_header.m_samples - adec->m_samplesDecoded;
		if (left < samples)
		{
			samples = left;
		}
		adec->m_samplesDecoded += samples;
		for (unsigned int i = 0; i < channels; ++i)
		{
			int bytes = samples * 2;
			if (adec->m_floatOutput != 0)
			{
				bytes = samples * 4;
			}
			CriSjChunk decoded;
			CriSjChunk rest;
			criSj_SplitChunk(&room[i], bytes, &decoded, &rest);
			criSj_PutChunk(outputs[i], 1, &decoded);
			criSj_UngetChunk(outputs[i], 0, &rest);
		}
		criSj_PutChunk(input, 0, &chunk);
	}

	// a step of the decoder: the header, then the blocks; ended once the input has ended and is empty
	int criAdec_Execute(CriAdec* adec)
	{
		if (adec->m_inputEnded == 1 && criSj_GetTotalSize(adec->m_input, 1) == 0)
		{
			adec->m_status = 3;
		}
		if (adec->m_status == 1)
		{
			criadec_execute_prep(adec);
		}
		if (adec->m_status == 2)
		{
			criadec_execute_exec(adec);
		}
		return 0;
	}

	void criAdec_SetInputEnd(CriAdec* adec)
	{
		adec->m_inputEnded = 1;
	}

	// a header made up for a stream without one (18-byte blocks, 4-bit samples, a 500 Hz cutoff, no
	// delay values), the decoder core set up for it
	void criAdec_InsertDummyHeader(CriAdec* adec, int channels, unsigned int rate, unsigned int samples)
	{
		CriAdxDecCore* const core = &adec->m_core;
		if (adec->m_status == 1)
		{
			CriAdxHeader* const info = &adec->m_header;
			memset(info, 0, sizeof(*info));
			info->m_rate = rate;
			info->m_version = 4;
			info->m_encoding = 3;
			info->m_bits = 4;
			info->m_blockSize = 0x12;
			info->m_channels = channels;
			info->m_samples = samples;
			info->m_samplesPerBlock = 0x20;
			info->m_cutoff = 500;
			for (int i = 0; i < info->m_channels; ++i)
			{
				info->m_delayFirst[i] = 0;
				info->m_delaySecond[i] = 0;
			}
			info->m_loops = 1;
			criAdxDecCore_Reset(core);
			criAdxDecCore_SetNumChan(core, info->m_channels);
			criAdxDecCore_SetEncryptionKey(core, 0, 0, 0);
			criAdxDecCore_SetCutoffFreqency(core, info->m_cutoff, info->m_rate);
			for (int i = 0; i < info->m_channels; ++i)
			{
				criAdxDecCore_SetDlyVal(core, static_cast<unsigned int>(i), info->m_delayFirst[i], info->m_delaySecond[i]);
			}
			adec->m_samplesDecoded = 0;
			adec->m_status = 2;
		}
	}

	// an ADX decoder (0x104 bytes) with room for an output joint per channel; a sample is 2 bytes,
	// 4 for float output
	CriAdec* criAdec_Create(_criheap_struct* heap, int channels, int floatOutput)
	{
		CriAdec* const adec = static_cast<CriAdec*>(criHeap_AllocFix(heap, sizeof(CriAdec), "CriAdec", 0));
		if (adec == 0)
		{
			return 0;
		}
		memset(adec, 0, sizeof(CriAdec));
		adec->m_heap = heap;
		CriSjObject** const outputs = static_cast<CriSjObject**>(criHeap_AllocFix(heap, channels * 4, "CriAdecSjo", 0));
		adec->m_outputs = outputs;
		if (outputs == 0)
		{
			criHeap_Free(adec->m_heap, adec);
			return 0;
		}
		memset(outputs, 0, channels * 4);
		adec->m_floatOutput = floatOutput;
		adec->m_inputEnded = 0;
		adec->m_sampleSize = floatOutput != 0 ? 4 : 2;
		return adec;
	}
}  // extern "C"
