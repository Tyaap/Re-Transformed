// CRI M2V: the slices (one, or shared out to the worker threads).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include <string.h>

extern "C"
{
	void M2VIDCT_SetWork(MpvM2v* m2v);
	void mpvm2v_DecodeSlice(MpvM2v* m2v, SJ sj);

	void m2vsl_DecSliceOne(MpvM2v* m2v, SJ sj, int* result)
	{
		result[4] = -1;
		result[0] = 0;
		result[1] = 0;
		result[2] = 0;
		result[3] = -1;
		result[5] = 0;
		m2v->m_errors = 0;
		m2v->m_vectorsClamped = 0;
		mpvm2v_DecodeSlice(m2v, sj);
		m2v->m_totalErrors += m2v->m_errors;
		m2v->m_totalVectorsClamped += m2v->m_vectorsClamped;
		if (static_cast<unsigned int>(m2v->m_address) >= static_cast<unsigned int>(m2v->m_mbHeight * m2v->m_mbWidth - 1))
		{
			result[5] = 1;
			result[0] = m2v->m_errors;
			result[1] = 0;
			result[2] = m2v->m_vectorsClamped;
			M2VCONCEAL_GetMbaInfo(m2v, result + 3, result + 4);
		}
	}

	MpvM2v* m2vsl_DuplicateObj(MpvM2v* m2v, int worker)
	{
		MpvM2v* const copy = m2v + worker;
		memcpy(copy, m2v, offsetof(MpvM2v, m_unused1B78));
		M2VIDCT_SetWork(copy);
		return copy;
	}

	// the M2V slice decoding asked to stop (the multi-threaded decoder's table, 0x00BBEF48)
	void m2vsl_RequestStop(MpvM2v* m2v)
	{
		if (m2v != 0)
		{
			m2v->m_aborted = 1;
		}
	}

	// The slices that follow while their start codes stay the same, their results added up; the last
	// one's position is reported.
	void m2vsl_DecSlices(MpvM2v* m2v, SJ sj, int* out)
	{
		int result[6];
		unsigned int code;
		unsigned int next;
		out[0] = 0;
		out[1] = 0;
		out[2] = 0;
		out[5] = 0;
		out[3] = -1;
		out[4] = -1;
		if ((MPV_GoGetNextDelimSj(sj, &code) & 1) == 0)
		{
			return;
		}
		M2VCONCEAL_StartTask(m2v);
		MPV_GoGetNextDelimSj(sj, &next);
		while (code == next)
		{
			++m2v->m_slicesDecoded;
			m2vsl_DecSliceOne(m2v, sj, result);
			out[1] += result[1];
			out[0] += result[0];
			out[2] += result[2];
			const int errors = result[0] + result[2];
			if (errors != 0)
			{
				m2v->m_sliceErrors += errors;
				if (m2v->m_tolerateSliceErrors == 0)
				{
					break;
				}
				m2v->m_toleratedSliceErrors += errors;
			}
			if (result[5] != 0 || m2v->m_aborted != 0)
			{
				break;
			}
			MPV_GoGetNextDelimSj(sj, &next);
		}
		out[3] = result[3];
		out[4] = result[4];
		out[5] = result[5];
	}

	// a gap between two workers' slices (the task interface's slot 3): the rows up to the given one
	// taken as decoded, the decoder moved to the given macroblock and its macroblock start step run
	void m2vsl_ConcealTaskGap(MpvM2v* m2v, int lastRow, int address)
	{
		m2v->m_lastRow = lastRow;
		m2v->m_address = address;
		m2v->m_beginMacroblock(m2v);
	}
}  // extern "C"
