// Parameter lists and every local name are descriptive
// guesses.
//
// The demultiplexer (0x24 bytes): the heap, ready (+0x4), its status (+0x5: 1 running, 2 the
// input ended, 3 done), the input has ended (+0x6), pass everything through (+0x7), the outputs
// (+0x8 of them, plus one for the rest; +0x10, 12 bytes each: the joint, the chunk ID wanted
// (0 any), the channel wanted (-1 any)), the input joint (+0xC), the joint of chunks handed out
// (+0x14), the default output (+0x18), the input's next chunk (+0x1C).
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriUsfHeader.h"
#include <string.h>

// an output: its joint, the chunk ID it wants (0 any), the channel it wants (-1 any)
struct CriUsfDmxOutput
{
	CriSjObject* m_sj;                  // +0x0 a universal joint
	unsigned int m_id;                  // +0x4
	int m_channel;                      // +0x8
};

// the demultiplexer (0x24 bytes)
struct CriUsfDmx
{
	_criheap_struct* m_heap;                       // +0x00
	char m_ready;                       // +0x04
	char m_status;                      // +0x05 1 running, 2 the input ended, 3 done
	char m_inputEnded;                  // +0x06
	char m_throughout;                  // +0x07 pass everything through
	int m_numOutputs;                   // +0x08 (the table has one more: the rest)
	CriSjObject* m_input;               // +0x0C
	CriUsfDmxOutput* m_outputs;         // +0x10
	CriSjUni* m_given;                  // +0x14 the chunks handed out
	CriSjUni* m_default;                // +0x18 the default output
	CriSjChunk m_next;                  // +0x1C the input's next chunk
};
static_assert(sizeof(CriUsfDmx) == 0x24, "layout of CriUsfDmx");

extern "C"
{
	void criUsfDmx_Destroy(CriUsfDmx* dmx);
	void criUsfDmx_SetOutputSj(CriUsfDmx* dmx, int index, CriSjObject* sj, unsigned int id, int channel);
}

extern "C"
{
	void criUsfDmx_Destroy(CriUsfDmx* dmx)
	{
		if (dmx != 0)
		{
			_criheap_struct* const heap = dmx->m_heap;
			if (dmx->m_outputs != 0)
			{
				criHeap_Free(heap, dmx->m_outputs);
			}
			if (dmx->m_given != 0)
			{
				criSj_Destroy(dmx->m_given);
			}
			if (dmx->m_default != 0)
			{
				criSj_Destroy(dmx->m_default);
			}
			criHeap_Free(heap, dmx);
		}
	}

	int criUsfDmx_GetStatus(const CriUsfDmx* dmx)
	{
		if (dmx == 0)
		{
			return 0;
		}
		return dmx->m_status;
	}

	void criUsfDmx_Start(CriUsfDmx* dmx)
	{
		dmx->m_inputEnded = 0;
		dmx->m_status = 1;
	}

	void criUsfDmx_SetInputSj(CriUsfDmx* dmx, CriSjObject* sj)
	{
		dmx->m_input = sj;
	}

	void criUsfDmx_SetOutputSj(CriUsfDmx* dmx, int index, CriSjObject* sj, unsigned int id, int channel)
	{
		dmx->m_outputs[index].m_sj = sj;
		dmx->m_outputs[index].m_id = id;
		dmx->m_outputs[index].m_channel = channel;
	}

	void criUsfDmx_SetThrououtSwitch(CriUsfDmx* dmx, char on)
	{
		dmx->m_throughout = on;
	}

	void criUsfDmx_SetInputEnd(CriUsfDmx* dmx)
	{
		dmx->m_inputEnded = 1;
	}

	// the zero padding at the input's head handed out (to the default output), up to the next chunk
	void criusfdmx_discard_zerodata(CriUsfDmx* dmx)
	{
		CriSjUni* const given = dmx->m_given;
		CriSjObject* const input = dmx->m_input;
		CriSjUni* const output = dmx->m_default;
		CriSjChunk chunk;
		criSj_GetChunk(input, 1, 0x7FFFFFFF, &chunk);
		for (int i = 1; i < static_cast<int>(chunk.m_size); ++i)
		{
			if (chunk.m_data[i] != 0)
			{
				CriSjChunk rest;
				criSj_SplitChunk(&chunk, i, &chunk, &rest);
				criSj_UngetChunk(input, 1, &rest);
				criSj_PutChunk(given, 1, &chunk);
				criSj_PutChunk(dmx->m_default, 1, &chunk);
				return;
			}
		}
		criSj_PutChunk(given, 1, &chunk);
		criSj_PutChunk(output, 1, &chunk);
	}

	// a demultiplexer (0x24 bytes) for the outputs asked for (and the default one)
	CriUsfDmx* criUsfDmx_Create(_criheap_struct* heap, int outputs)
	{
		CriUsfDmx* const dmx = static_cast<CriUsfDmx*>(criHeap_AllocFix(heap, sizeof(CriUsfDmx), "CriUsfDmx", 0));
		if (dmx == 0)
		{
			return 0;
		}
		memset(dmx, 0, sizeof(CriUsfDmx));
		dmx->m_heap = heap;
		dmx->m_numOutputs = outputs;
		const unsigned int size = (outputs + 1) * sizeof(CriUsfDmxOutput);
		dmx->m_status = 0;
		dmx->m_input = 0;
		CriUsfDmxOutput* const table = static_cast<CriUsfDmxOutput*>(criHeap_AllocFix(heap, static_cast<int>(size), "CriUsfDmxOut", 0));
		dmx->m_outputs = table;
		if (table != 0)
		{
			memset(table, 0, size);
			dmx->m_inputEnded = 0;
			CriSjUni* const given = criSj_CreateUniversal(heap, 0, 0x80);
			dmx->m_given = given;
			if (given != 0)
			{
				CriSjUni* const output = criSj_CreateUniversal(heap, 0, 0x80);
				dmx->m_default = output;
				if (output != 0)
				{
					criUsfDmx_SetOutputSj(dmx, dmx->m_numOutputs, output, 0, -1);
					dmx->m_ready = 1;
					memset(&dmx->m_next, 0, sizeof(dmx->m_next));
					return dmx;
				}
			}
		}
		criUsfDmx_Destroy(dmx);
		return 0;
	}

	// stopped: the chunks handed out given back, the outputs cleared (but the default one)
	void criUsfDmx_Stop(CriUsfDmx* dmx)
	{
		dmx->m_status = 0;
		dmx->m_ready = 0;
		while (criSj_GetTotalSize(dmx->m_given, 1) != 0)
		{
			CriSjChunk chunk;
			criSj_GetChunk(dmx->m_given, 1, -1, &chunk);
			if (chunk.m_data == 0 || chunk.m_size == 0)
			{
				for (;;)
				{
				}
			}
			criSj_PutChunk(dmx->m_given, 0, &chunk);
		}
		memset(dmx->m_outputs, 0, (dmx->m_numOutputs + 1) * sizeof(CriUsfDmxOutput));
		dmx->m_inputEnded = 0;
		criSj_Reset(dmx->m_given);
		criSj_Reset(dmx->m_default);
		criUsfDmx_SetOutputSj(dmx, dmx->m_numOutputs, dmx->m_default, 0, -1);
		dmx->m_status = 0;
		dmx->m_ready = 1;
	}

	// the chunks the outputs have used given back to the input (as far as they were handed out),
	// then the input's chunks handed to the outputs that want them (a chunk split over the ring
	// buffer's end taken in two parts), until an output is full or a chunk wants no output
	void criusfdmx_exec_decode(CriUsfDmx* dmx)
	{
		CriSjObject* const input = dmx->m_input;
		int outputs = dmx->m_numOutputs;
		CriSjUni* const given = dmx->m_given;
		CriUsfDmxOutput* const table = dmx->m_outputs;
		CriSjChunk chunk;
		CriSjChunk used;
		CriSjChunk second;
		int i;
		if (dmx->m_throughout == 1)
		{
			CriSjObject* const rest = table[outputs].m_sj;
			criSj_GetChunk(rest, 1, -1, &chunk);
			while (chunk.m_size != 0)
			{
				criSj_PutChunk(rest, 0, &chunk);
				criSj_GetChunk(rest, 1, -1, &chunk);
			}
			++outputs;
		}
		do
		{
			criSj_GetChunk(given, 1, -1, &chunk);
			if (chunk.m_size == 0)
			{
				if (dmx->m_status == 2)
				{
					dmx->m_status = 3;
					return;
				}
				goto supply;
			}
			for (i = 0; i < outputs; ++i)
			{
				CriSjObject* const sj = table[i].m_sj;
				if (sj != 0)
				{
					criSj_GetChunk(sj, 0, -1, &used);
					if (chunk.m_data == used.m_data)
					{
						const unsigned int length = used.m_size <= chunk.m_size ? used.m_size : chunk.m_size;
						CriSjChunk chunkRest;
						CriSjChunk usedRest;
						criSj_SplitChunk(&chunk, length, &chunk, &chunkRest);
						criSj_SplitChunk(&used, length, &used, &usedRest);
						criSj_PutChunk(input, 0, &chunk);
						criSj_UngetChunk(given, 1, &chunkRest);
						criSj_UngetChunk(table[i].m_sj, 0, &usedRest);
						break;
					}
					criSj_UngetChunk(sj, 0, &used);
				}
			}
		} while (i != outputs);
		criSj_UngetChunk(given, 1, &chunk);
	supply:
		do
		{
			int waiting;
			for (;;)
			{
				waiting = criSj_GetTotalSize(input, 1);
				criSj_GetChunk(input, 1, 0x7FFFFFFF, &chunk);
				if (chunk.m_size == 0)
				{
					if (dmx->m_inputEnded != 1)
					{
						return;
					}
					dmx->m_status = 2;
					return;
				}
				waiting -= chunk.m_size;
				if (*chunk.m_data != 0)
				{
					break;
				}
				criSj_UngetChunk(input, 1, &chunk);
				criusfdmx_discard_zerodata(dmx);
			}
			second.m_size = 0;
			second.m_data = 0;
			CriUsfHeader header;
			criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header);
			unsigned int length = header.m_size + 8;
			CriSjChunk* part;
			if (chunk.m_size < length)
			{
				if (waiting < 1)
				{
					goto unget;
				}
				criSj_GetChunk(input, 1, 0x7FFFFFFF, &second);
				if (second.m_size + chunk.m_size < header.m_size + 8)
				{
					criSj_UngetChunk(input, 1, &second);
					criSj_UngetChunk(input, 1, &chunk);
					return;
				}
				part = &second;
				length = header.m_size - chunk.m_size + 8;
			}
			else
			{
				part = &chunk;
			}
			CriSjChunk rest;
			criSj_SplitChunk(part, length, part, &rest);
			criSj_UngetChunk(input, 1, &rest);
			for (i = 0; i < outputs; ++i)
			{
				const CriUsfDmxOutput* const entry = &table[i];
				if (entry->m_sj != 0 && (entry->m_id == 0 || entry->m_id == header.m_id) && (entry->m_channel == -1 || entry->m_channel == header.m_channel))
				{
					if (criSjUni_GetNumChainPool(given) < 2)
					{
						goto full;
					}
					CriSjUni* const sj = static_cast<CriSjUni*>(table[i].m_sj);
					if (criSjUni_GetNumChainPool(sj) < 2)
					{
						goto full;
					}
					criSj_PutChunk(sj, 1, &chunk);
					criSj_PutChunk(given, 1, &chunk);
					chunk.m_data = 0;
					chunk.m_size = 0;
					if (second.m_data != 0)
					{
						criSj_PutChunk(sj, 1, &second);
						criSj_PutChunk(given, 1, &second);
						second.m_data = 0;
						second.m_size = 0;
					}
					break;
				}
			}
		} while (i != outputs);
	full:
		if (second.m_data != 0)
		{
			criSj_UngetChunk(input, 1, &second);
		}
	unget:
		criSj_UngetChunk(input, 1, &chunk);
	}

	void criUsfDmx_Execute(CriUsfDmx* dmx)
	{
		if (dmx->m_status == 1 || dmx->m_status == 2)
		{
			criusfdmx_exec_decode(dmx);
		}
		if (dmx->m_given != 0)
		{
			criSj_GetChunk(dmx->m_given, 1, -1, &dmx->m_next);
			criSj_UngetChunk(dmx->m_given, 1, &dmx->m_next);
		}
	}
}  // extern "C"
