// beside it in the image (decomp/_unsorted/sub_00900000.cpp).
//
// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists.
//
// A ring buffer joint (0x3C bytes): its interface, its name, its lock (+0x8), +0xC, the data on
// lane 1 (+0x10) and the room on lane 0 (+0x14), the read positions of lanes 0 and 1 (+0x18 /
// +0x1C), the buffer (+0x20), its size (+0x24) and the extra bytes past its end that mirror its
// start (+0x28), the bytes moved per lane (+0x2C ..).
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriSjObjects.h"
#include <string.h>

extern "C"
{
	extern CriSjInterface g_criSjRbf_Interface;                                   // 0x00BBE9F4
}

extern "C"
{
	int criSjRbf_CalculateWorkSize(const CriSjRbfConfig* config)
	{
		int base = 0x44;
		if (config->m_useCs == 1)
		{
			base = 0x8C;
		}
		return config->m_align + config->m_extra + config->m_size + base;
	}

	// a ring buffer joint in the work given: the object, its lock when asked for, the buffer (with
	// its extra bytes)
	CriSjRbf* criSjRbf_Create(const CriSjRbfConfig* config, void* work, int size)
	{
		CriFixedAllocator allocator;
		criFixedAllocator_Create(work, size, &allocator);
		CriSjRbf* const sj = static_cast<CriSjRbf*>(criFixedAllocator_Allocate(&allocator, sizeof(CriSjRbf), 8));
		memset(sj, 0, sizeof(CriSjRbf));
		sj->m_interface = &g_criSjRbf_Interface;
		sj->m_name = "CriSjRbf";
		if (config->m_useCs == 1)
		{
			CRITICAL_SECTION* const cs = criCs_Create(criFixedAllocator_Allocate(&allocator, 0x48, 1), 0x48);
			sj->m_cs = cs;
			if (cs == 0)
			{
				criErr_Notify(0, "E09021620B:Failed in criCs_Create().");
				return 0;
			}
		}
		else
		{
			sj->m_cs = 0;
		}
		sj->m_userName = config->m_name;
		sj->m_buffer = static_cast<unsigned char*>(criFixedAllocator_Allocate(&allocator, config->m_size + config->m_extra, config->m_align));
		sj->m_size = config->m_size;
		sj->m_extra = config->m_extra;
		criSj_Reset(sj);
		criFixedAllocator_Destroy(&allocator);
		return sj;
	}

	// a joint's lock destroyed (the first entry of the joints' interfaces)
	void criSj_DestroyCs(CriSjObject* sj)
	{
		if (sj->m_cs != 0)
		{
			criCs_Destroy(sj->m_cs);
			sj->m_cs = 0;
		}
	}

	int criSjRbf_GetTotalSize(CriSjObject* object, int lane)
	{
		const CriSjRbf* const sj = static_cast<const CriSjRbf*>(object);
		if (lane == 1)
		{
			return sj->m_lane1Data;
		}
		if (lane == 0)
		{
			return sj->m_lane0Room;
		}
		return 0;
	}

	void criSjRbf_Reset(CriSjObject* object)
	{
		CriSjRbf* const sj = static_cast<CriSjRbf*>(object);
		criSjUni_enterCs(sj);
		sj->m_lane1Data = 0;
		sj->m_readPosition0 = 0;
		sj->m_readPosition1 = 0;
		sj->m_lane0Taken = 0;
		sj->m_lane0Put = 0;
		sj->m_lane1Taken = 0;
		sj->m_lane1Put = 0;
		sj->m_lane0Room = sj->m_size;
		criSjUni_leaveCs(sj);
	}

	// a chunk of a lane from its read position: at most the bytes asked for, the lane's bytes and
	// the bytes to the buffer's end (and its mirrored extra)
	void criSjRbf_GetChunk(CriSjObject* object, int lane, unsigned int bytes, CriSjChunk* chunk)
	{
		CriSjRbf* const sj = static_cast<CriSjRbf*>(object);
		criSjUni_enterCs(sj);
		if (lane == 0)
		{
			unsigned int length = sj->m_extra - sj->m_readPosition0 + sj->m_size;
			if (sj->m_lane0Room < length)
			{
				length = sj->m_lane0Room;
			}
			chunk->m_size = length;
			if (length < bytes)
			{
				bytes = length;
			}
			chunk->m_size = bytes;
			chunk->m_data = sj->m_buffer + sj->m_readPosition0;
			sj->m_readPosition0 = (sj->m_readPosition0 + bytes) % sj->m_size;
			sj->m_lane0Room -= chunk->m_size;
			sj->m_lane0Taken += chunk->m_size;
		}
		else if (lane == 1)
		{
			unsigned int length = sj->m_extra - sj->m_readPosition1 + sj->m_size;
			if (sj->m_lane1Data < length)
			{
				length = sj->m_lane1Data;
			}
			chunk->m_size = length;
			if (length < bytes)
			{
				bytes = length;
			}
			chunk->m_size = bytes;
			chunk->m_data = sj->m_buffer + sj->m_readPosition1;
			sj->m_readPosition1 = (sj->m_readPosition1 + bytes) % sj->m_size;
			sj->m_lane1Data -= chunk->m_size;
			sj->m_lane1Taken += chunk->m_size;
		}
		else
		{
			chunk->m_size = 0;
			chunk->m_data = 0;
		}
		criSjUni_leaveCs(sj);
	}

	// a chunk put on a lane: data on lane 1 (copied to keep the extra bytes past the buffer's end and
	// its start the same), room on lane 0
	void criSjRbf_PutChunk(CriSjObject* object, int lane, CriSjChunk* chunk)
	{
		CriSjRbf* const sj = static_cast<CriSjRbf*>(object);
		unsigned int length = chunk->m_size;
		if (length > 0 && chunk->m_data != 0)
		{
			if (lane == 1)
			{
				const unsigned int offset = static_cast<unsigned int>(chunk->m_data - sj->m_buffer);
				if (offset < sj->m_extra)
				{
					unsigned int copy = sj->m_extra - offset;
					if (length < copy)
					{
						copy = length;
					}
					memcpy(sj->m_buffer + sj->m_size + offset, chunk->m_data, copy);
				}
				length = chunk->m_size;
				const unsigned int end = length + static_cast<unsigned int>(chunk->m_data - sj->m_buffer);
				if (end > sj->m_size)
				{
					const unsigned int over = end - sj->m_size;
					if (length >= over)
					{
						length = over;
					}
					memcpy(sj->m_buffer, sj->m_buffer + (end - length), length);
				}
				criSjUni_enterCs(sj);
				sj->m_lane1Data += chunk->m_size;
				sj->m_lane1Put += chunk->m_size;
			}
			else
			{
				if (lane != 0)
				{
					chunk->m_size = 0;
					chunk->m_data = 0;
					return;
				}
				criSjUni_enterCs(sj);
				sj->m_lane0Room += chunk->m_size;
				sj->m_lane0Put += chunk->m_size;
			}
			criSjUni_leaveCs(sj);
		}
	}

	// a chunk given back to the lane it was taken from (it must be the last one taken)
	void criSjRbf_UngetChunk(CriSjObject* object, int lane, CriSjChunk* chunk)
	{
		CriSjRbf* const sj = static_cast<CriSjRbf*>(object);
		if (chunk->m_size > 0 && chunk->m_data != 0)
		{
			if (lane == 0)
			{
				criSjUni_enterCs(sj);
				const unsigned int size = sj->m_size;
				const unsigned int position = (sj->m_readPosition0 - chunk->m_size + size) % size;
				if (position == static_cast<unsigned int>(chunk->m_data - sj->m_buffer) % size)
				{
					sj->m_readPosition0 = position;
					sj->m_lane0Room += chunk->m_size;
					sj->m_lane0Taken -= chunk->m_size;
				}
			}
			else
			{
				if (lane != 1)
				{
					chunk->m_size = 0;
					chunk->m_data = 0;
					return;
				}
				criSjUni_enterCs(sj);
				const unsigned int size = sj->m_size;
				const unsigned int position = (size - chunk->m_size + sj->m_readPosition1) % size;
				if (position == static_cast<unsigned int>(chunk->m_data - sj->m_buffer) % size)
				{
					sj->m_readPosition1 = position;
					sj->m_lane1Data += chunk->m_size;
					sj->m_lane1Taken -= chunk->m_size;
				}
			}
			criSjUni_leaveCs(sj);
		}
	}

	// the interface of a ring buffer stream joint
	CriSjInterface g_criSjRbf_Interface =
	{
		&criSj_DestroyCs,
		&criSjRbf_Reset,
		&criSjRbf_GetChunk,
		&criSjRbf_UngetChunk,
		&criSjRbf_PutChunk,
		&criSjRbf_GetTotalSize
	};    // 0x00BBE9F4
}  // extern "C"
