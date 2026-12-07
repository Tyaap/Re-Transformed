// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists. Several of these functions take their handle in a
// register in the original (whole-program optimisation); here it is an ordinary parameter.
//
// The handle (0x1BC bytes) is read through VM():
// The handle's functions are reached through two interface tables (0x00BBCF60, 0x00BBCFC0, the
// second the alpha channel's); the slot order of the first is the 2.68 library's
// crivmpv_vtbl without CalcVmpvWorkSize, which names the small accessors.
//
//   +0x004 created, +0x008 the heap, +0x00C the state (2 decoding, 4 error)
//   +0x01C / +0x020 the size, +0x024 / +0x02C the frame pool's frames (0x98 bytes of
//          information each, +0x034), +0x030 a frame's size, +0x03C the frame pool joint
//          (lanes: 0 free, 1 decoded, 2 forward reference, 3 backward reference)
//   +0x044 the MPV decoder, +0x048 .. +0x066 the reference planes, +0x078 the frame decoding
//   +0x08C the picture attributes, +0x11C the input joint, +0x120 .. +0x13C counters
//   +0x14C the concatenation table (8 entries: the movie, its first frame)
//   +0x190 / +0x198 the picture callbacks, +0x1A0 the ring buffer joint, +0x1B0 / +0x1B4 offsets
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriUsf/CriUsfHeader.h"
#include <string.h>
#include <windows.h>

extern "C"
{
	const char* g_criVmpv_VersionString;                             // 0x00C57ED8
	extern CriVdecInterface g_criVmpv_Interface;
	extern CriVdecAlphaInterface g_criVmpv_AlphaInterface;

	// the start codes' classes (a mask of what each code begins; 0x01 .. 0xAF the slices)
	extern const unsigned char g_crivmpv_StartCodeClass[0x100] =
	{
		0x04, 0x03, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
		0x00, 0x00, 0x20, 0x40, 0x00, 0x10, 0x00, 0x80, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
	};    // 0x00A5D310

	void crivmpv_occurUserError(void* object, const char* message, unsigned int code);
	const unsigned char* MPV_SearchDelim(const unsigned char* data, int len, int mask);

	// the library's set up: the times it was initialised, the work the user gave (none: the
	// library's own) and the work handed to the MPV library
	int g_crivmpv_MpvWorkCount;                                      // 0x00CD9F60
	char* g_crivmpv_MpvWork;                                         // 0x00CD9F64
	int g_crivmpv_cnt_init;                                          // 0x00CD9F68  crivmpv_cnt_init
	char* g_crivmpv_usr_workptr;                                     // 0x00CD9F6C  crivmpv_usr_workptr
	int g_crivmpv_usr_max_mpvhn;                                     // 0x00CD9F74  crivmpv_usr_max_mpvhn
	__declspec(align(16)) char g_crivmpv_libwork[0x82080];  // 0x00C57EE0 crivmpv_libwork (0x41 handles of 0x2000, aligned to 0x80)
}

extern "C"
{
	namespace
	{
		// a chunk of the frame pool joint is one pool frame
		inline CrivmpvFrameInfo* PoolFrame(const CriSjChunk& chunk)
		{
			return reinterpret_cast<CrivmpvFrameInfo*>(chunk.m_data);
		}

		// the layout of a frame in the pool for the picture size: the luma plane in 128-byte columns
		// of 32 rows, then the chroma planes, each half wide and half high
		struct PoolLayout
		{
			int lumaSize;
			int chromaSize;
			short lumaPitch;
			short chromaPitch;
		};

		inline void GetPoolLayout(int width, int height, PoolLayout& layout)
		{
			const int aligned = (width + 0xF) / 0x10 * 0x10;
			const int lumaColumns = (aligned + 0x7F) / 0x80;
			const int chromaColumns = (aligned / 2 + 0x7F) / 0x80;
			const int rows = (height + 0x1F) / 0x20;
			layout.lumaSize = rows * lumaColumns * 0x1000;
			layout.chromaSize = rows * 0x20 / 2 * chromaColumns * 0x80;
			layout.lumaPitch = static_cast<short>(lumaColumns << 7);
			layout.chromaPitch = static_cast<short>(chromaColumns << 7);
		}
	}

	// the library's first initialisation sets up the stream joints and the MPV library, in the
	// user's work (for the handles asked for, 4-byte aligned) or else its own (0x40)
	void criVmpv_Initialize()
	{
		if (g_crivmpv_cnt_init == 0)
		{
			g_crivmpv_MpvWorkCount = 0;
			g_crivmpv_MpvWork = 0;
			if (g_crivmpv_usr_workptr == 0)
			{
				g_crivmpv_MpvWorkCount = 0x40;
				g_crivmpv_MpvWork = g_crivmpv_libwork;
			}
			else
			{
				g_crivmpv_MpvWorkCount = g_crivmpv_usr_max_mpvhn * 4;
				g_crivmpv_MpvWork = reinterpret_cast<char*>((reinterpret_cast<unsigned int>(g_crivmpv_usr_workptr) + 3) & ~3u);
			}
			SJRBF_Init();
			SJMEM_Init();
			SJUNI_Init();
			MPV_Init(g_crivmpv_MpvWorkCount, g_crivmpv_MpvWork);
		}
		++g_crivmpv_cnt_init;
	}

	// the last finalisation finishes the MPV library and the stream joints
	void criVmpv_Finalize()
	{
		if (--g_crivmpv_cnt_init == 0)
		{
			MPV_Finish();
			SJUNI_Finish();
			SJMEM_Finish();
			SJRBF_Finish();
		}
	}

	// the processors the decoder's helper threads may use (MPV condition 13): the player's mask, or
	// with -1 every processor but the first
	void crivmpv_SetDecodeThreads(CriVmpv* vmpv, unsigned int mask)
	{
		MpvDecoder* const mpv = vmpv != 0 ? vmpv->m_mpv : 0;
		if (mask == 0xFFFFFFFF)
		{
			SYSTEM_INFO info;
			GetSystemInfo(&info);
			mask = 0;
			for (unsigned int i = 1; i < info.dwNumberOfProcessors; ++i)
			{
				mask |= 1 << i;
			}
		}
		MPV_SetCond(mpv, 0xD, static_cast<int>(mask));
	}

	void criVmpv_Destroy(CriVmpv* vmpv)
	{
		SjRbf* const rbf = vmpv->m_ringBuffer;
		MpvDecoder* const mpv = vmpv->m_mpv;
		_criheap_struct* const heap = vmpv->m_heap;
		vmpv->m_created = 0;
		vmpv->m_state = 0;
		if (rbf != 0)
		{
			rbf->vtbl->Destroy(rbf);
			vmpv->m_ringBuffer = 0;
		}
		if (vmpv->m_framePool != 0)
		{
			criSj_Destroy(vmpv->m_framePool);
			vmpv->m_framePool = 0;
		}
		if (vmpv->m_frameInfos != 0)
		{
			for (unsigned int i = 0; i < vmpv->m_frames; ++i)
			{
				void* const buffer = vmpv->m_frameInfos[i].m_buffer;
				if (buffer != 0)
				{
					criHeap_Free(heap, buffer);
				}
			}
			criHeap_Free(heap, vmpv->m_frameInfos);
		}
		if (vmpv->m_input != 0)
		{
			criSj_Destroy(vmpv->m_input);
			vmpv->m_input = 0;
		}
		if (mpv != 0)
		{
			MPV_Destroy(mpv);
		}
		criHeap_Free(heap, vmpv);
	}

	// the input given back and cleared, the counters cleared and the frame pool refilled
	void criVmpv_StopComplete(CriVmpv* vmpv)
	{
		vmpv->m_created = 0;
		while (criSj_GetTotalSize(vmpv->m_input, 2) != 0)
		{
			CriSjChunk chunk;
			criSj_GetChunk(vmpv->m_input, 2, -1, &chunk);
			criSj_PutChunk(vmpv->m_input, 0, &chunk);
		}
		if (vmpv->m_input != 0)
		{
			criSj_Reset(vmpv->m_input);
		}
		vmpv->m_count128 = 0;
		vmpv->m_count12C = 0;
		vmpv->m_count130 = 0;
		vmpv->m_count134 = 0;
		vmpv->m_count138 = 0;
		vmpv->m_count13C = 0;
		vmpv->m_numPictureData = 0;
		vmpv->m_count124 = 0;
		// every frame of the pool back on the free lane, its information cleared
		criSj_Reset(vmpv->m_framePool);
		for (unsigned int i = 0; i < vmpv->m_frames; ++i)
		{
			CriSjChunk chunk;
			chunk.m_size = vmpv->m_frameInfoSize;
			CrivmpvFrameInfo* const frame = &vmpv->m_frameInfos[i];
			chunk.m_data = reinterpret_cast<unsigned char*>(frame);
			memset(&frame->m_info, 0, sizeof(frame->m_info));
			criSj_PutChunk(vmpv->m_framePool, 0, &chunk);
		}
		vmpv->m_frame.m_forward.m_planeY = 0;
		vmpv->m_frame.m_backward.m_planeY = 0;
		vmpv->m_frame.m_workBuffer = 0;
		vmpv->m_pPixels = 0;
		vmpv->m_state = 0;
		vmpv->m_created = 1;
	}

	void crivmpv_SetPictureCallback(CriVmpv* vmpv, CrivmpvSequenceFn callback, CriMvPlayer* player)
	{
		vmpv->m_sequenceCallback = callback;
		vmpv->m_sequenceObject = player;
	}

	// the next movie of a concatenation: its number and first frame added to the table (the oldest
	// entry dropped when it is full)
	void updateConcatenateInfo(CriVmpv* vmpv)
	{
		CrivmpvConcat* const table = vmpv->m_concat;
		int i = 0;
		for (; i < 8; ++i)
		{
			if (table[i].m_firstFrame == 0)
			{
				break;
			}
		}
		if (i == 8)
		{
			for (int j = 0; j < 7; ++j)
			{
				table[j].m_movie = table[j + 1].m_movie;
				table[j].m_firstFrame = table[j + 1].m_firstFrame;
			}
			table[7].m_movie = 0;
			table[7].m_firstFrame = 0;
			i = 7;
		}
		table[i].m_movie = vmpv->m_count148;
		int frame = vmpv->m_count124;
		if (0 < vmpv->m_frameOffset)
		{
			frame += vmpv->m_frameOffset;
		}
		table[i].m_firstFrame = frame;
	}

	// the number of the concatenated movie a frame is in
	int crivmpv_GetConcatIndex(CriVmpv* vmpv, unsigned int frame)
	{
		const CrivmpvConcat* const table = vmpv->m_concat;
		int i = 0;
		for (; i < 8; ++i)
		{
			if (table[i].m_firstFrame == 0)
			{
				if (i == 0)
				{
					return 0;
				}
				return table[i - 1].m_movie + 1;
			}
			if (frame < static_cast<unsigned int>(table[i].m_firstFrame))
			{
				return table[i].m_movie;
			}
		}
		return table[7].m_movie + 1;
	}

	// a chunk that wraps around the end of the ring buffer (shorter than its header says)
	int isLoopBackChunk(const CriSjChunk* chunk)
	{
		CriUsfHeader header;
		if (criUsfCmn_ParseUsfHeaderStd(chunk->m_data, chunk->m_size, &header) != 0 && chunk->m_size != header.m_size + 8)
		{
			return 1;
		}
		return 0;
	}

	// the counters cleared and the frame pool refilled for a new start
	void crivmpv_Reset(CriVmpv* vmpv)
	{
		vmpv->m_count128 = 0;
		vmpv->m_count12C = 0;
		vmpv->m_count130 = 0;
		vmpv->m_count134 = 0;
		vmpv->m_count138 = 0;
		vmpv->m_count13C = 0;
		vmpv->m_state = 1;
		vmpv->m_supplyTerminated = 0;
		vmpv->m_stopRequested = 0;
		vmpv->m_isDecoding = 0;
		vmpv->m_numPictureData = 0;
		vmpv->m_poolFrameCount = 0;
		// every frame of the pool back on the free lane, its information cleared
		criSj_Reset(vmpv->m_framePool);
		for (unsigned int i = 0; i < vmpv->m_frames; ++i)
		{
			CriSjChunk chunk;
			chunk.m_size = vmpv->m_frameInfoSize;
			CrivmpvFrameInfo* const frame = &vmpv->m_frameInfos[i];
			chunk.m_data = reinterpret_cast<unsigned char*>(frame);
			memset(&frame->m_info, 0, sizeof(frame->m_info));
			criSj_PutChunk(vmpv->m_framePool, 0, &chunk);
		}
		vmpv->m_frame.m_forward.m_planeY = 0;
		vmpv->m_frame.m_backward.m_planeY = 0;
		vmpv->m_frame.m_workBuffer = 0;
		vmpv->m_pPixels = 0;
		vmpv->m_count140 = 0;
		vmpv->m_count144 = 0;
	}

	// the frame held by the caller given back to the lane it came from (the interface passes the
	// frame; the held one is used)
	void crivmpv_ReleaseHeldFrame(CriVmpv* vmpv, const CriMvFrameInfo* frame)
	{
		if (vmpv->m_pending.m_data != 0)
		{
			CriSjChunk chunk;
			chunk.m_data = vmpv->m_pending.m_data;
			chunk.m_size = vmpv->m_pending.m_size;
			criSj_PutChunk(vmpv->m_framePool, vmpv->m_pendingLane, &chunk);
			vmpv->m_pending.m_data = 0;
			vmpv->m_pending.m_size = 0;
		}
	}

	// the YUV interface's release: the held frame given back
	void criVmpv_ReleaseAlphaFramePointer(CriVmpv* vmpv, const CriMvAlphaFrameInfo* frame)
	{
		crivmpv_ReleaseHeldFrame(vmpv, 0);
	}

	// this version does not know the display size
	void criVmpv_GetVideoParameter(CriVmpv* vmpv, CrivmpvVideoParameters* parameters)
	{
		parameters->m_dispWidth = 0;
		parameters->m_dispHeight = 0;
	}

	void criVmpv_SetFramerate(CriVmpv* vmpv, int framerate)
	{
		vmpv->m_framerate = framerate;
	}

	int criVmpv_GetStatus(CriVmpv* vmpv)
	{
		return vmpv->m_state;
	}

	// table slot: marks the stop and asks the decoder to abort
	void crivmpv_RequestStop(CriVmpv* vmpv)
	{
		vmpv->m_stopRequested = 1;
		if (vmpv->m_mpv != 0)
		{
			MPV_RequestAbort(vmpv->m_mpv);
		}
	}

	// table slot: the time (first frame * 1000) of the concatenated movie a picture belongs to and the
	// frame rate. The last entry stands in when no entry has the movie number.
	void crivmpv_GetConcatTime(CriVmpv* vmpv, int picture, unsigned long long* time, unsigned long long* rate)
	{
		*time = 0;
		*rate = static_cast<unsigned int>(vmpv->m_framerate);
		if (picture != 0)
		{
			int index = 0;
			int found = 0;
			for (index = 0; index < 8; ++index)
			{
				if (vmpv->m_concat[index].m_movie == picture - 1)
				{
					found = index;
					break;
				}
			}
			if (index == 8)
			{
				found = 7;
			}
			*time = static_cast<unsigned long long>(static_cast<unsigned int>(vmpv->m_concat[found].m_firstFrame)) * 1000;
		}
	}

	// table slot: the number of pictures held and the frame pool joint's four lane sizes
	void crivmpv_GetFramePoolSizes(CriVmpv* vmpv, int* numPictures, int* lane1, int* lane3, int* lane2, int* lane0)
	{
		*lane1 = 0;
		*lane3 = 0;
		*lane2 = 0;
		*lane0 = 0;
		if (vmpv != 0 && vmpv->m_framePool != 0)
		{
			*numPictures = vmpv->m_numPictureData;
			*lane1 = criSj_GetTotalSize(vmpv->m_framePool, 1);
			*lane3 = criSj_GetTotalSize(vmpv->m_framePool, 3);
			*lane2 = criSj_GetTotalSize(vmpv->m_framePool, 2);
			*lane0 = criSj_GetTotalSize(vmpv->m_framePool, 0);
		}
	}

	CriSjObject* criVmpv_GetInputSj(CriVmpv* vmpv)
	{
		return vmpv->m_input;
	}

	// no more input will come
	void criVmpv_TerminateSupply(CriVmpv* vmpv)
	{
		vmpv->m_supplyTerminated = 1;
	}

	int criVmpv_GetNumPictureData(CriVmpv* vmpv)
	{
		return vmpv->m_numPictureData;
	}

	// the frames held in the pool's decoded (1) and backward-reference (3) lanes (their frame-info
	// chunks counted)
	int criVmpv_GetNumDecPool(CriVmpv* vmpv)
	{
		const int bytes = criSj_GetTotalSize(vmpv->m_framePool, 3) + criSj_GetTotalSize(vmpv->m_framePool, 1);
		return bytes / vmpv->m_frameInfoSize;
	}

	// a pool frame copied into the caller's planes (luma, then the two chroma planes)
	void crivmpv_CopyFrameToPlanes(CriVmpv* vmpv, const CriMvPlane* planes, const char* source)
	{
		// the pool's layout: the luma plane in 128-byte columns of 32 rows, then the chroma planes
		const int aligned = (vmpv->m_picAtr.m_width + 0xF) / 0x10 * 0x10;
		const int lumaColumns = (aligned + 0x7F) / 0x80;
		const int chromaColumns = (aligned / 2 + 0x7F) / 0x80;
		const int chromaPitch = static_cast<short>(chromaColumns << 7);
		const int rows = (vmpv->m_picAtr.m_height + 0x1F) / 0x20;
		const unsigned int lumaPitch = static_cast<short>(lumaColumns << 7);
		const char* cb = source + rows * lumaColumns * 0x1000;
		const char* cr = cb + rows * 0x20 / 2 * chromaColumns * 0x80;
		const unsigned int chromaWidth = (planes[0].m_width + 1) >> 1;
		const unsigned int chromaHeight = (planes[0].m_height + 1) >> 1;
		unsigned int length = planes[0].m_width < lumaPitch ? planes[0].m_width : lumaPitch;
		unsigned char* target = planes[0].m_data;
		for (unsigned int row = planes[0].m_height; row != 0; --row)
		{
			memcpy(target, source, length);
			source += lumaPitch;
			target += planes[0].m_pitch;
		}
		length = chromaWidth < static_cast<unsigned int>(chromaPitch) ? chromaWidth : static_cast<unsigned int>(chromaPitch);
		target = planes[1].m_data;
		for (unsigned int row = chromaHeight; row != 0; --row)
		{
			memcpy(target, cb, length);
			target += planes[1].m_pitch;
			cb += chromaPitch;
		}
		length = chromaWidth < static_cast<unsigned int>(chromaPitch) ? chromaWidth : static_cast<unsigned int>(chromaPitch);
		target = planes[2].m_data;
		for (unsigned int row = chromaHeight; row != 0; --row)
		{
			memcpy(target, cr, length);
			target += planes[2].m_pitch;
			cr += chromaPitch;
		}
	}

	// a frame skipped instead of decoded: only counted (+0x134 and +0x138)
	void criVmpv_SkipFrame(CriVmpv* vmpv)
	{
		vmpv->m_count134 += 1;
		vmpv->m_count138 += 1;
	}

	// a picture decoded from its data: through a memory joint over it, or (wrapping around the end
	// of the ring buffer) through the ring buffer joint set over both its parts; the bytes used
	int decodeFrmUsingSjrbf(CriVmpv* vmpv, const CriSjChunk* data, const CriSjChunk* loop, int* used, MpvFrame* planes)
	{
		SJ memory = 0;
		SJ sj;
		if (loop == 0)
		{
			memory = SJMEM_Create(data->m_data, data->m_size);
			sj = memory;
			if (memory == 0)
			{
				return -1;
			}
		}
		else
		{
			SjRbf* const rbf = vmpv->m_ringBuffer;
			sj = rbf;
			if (rbf == 0)
			{
				return -1;
			}
			const int offset = static_cast<int>(data->m_data - vmpv->m_buffer);
			const int length = vmpv->m_bufferExtra + loop->m_size;
			rbf->m_readPosition1 = offset;
			rbf->m_readPosition0 = length;
			rbf->m_lane0Room = offset - length;
			rbf->m_lane1Data = vmpv->m_bufferSize - (offset - length);
		}
		const int result = MPV_DecodeFrmSj(vmpv->m_mpv, sj, planes);
		*used = data->m_size - sj->vtbl->GetNumData(sj, 1);
		if (memory != 0)
		{
			memory->vtbl->Destroy(memory);
		}
		return result;
	}

	void crivmpv_AddDataLineToFramePool(CriVmpv* vmpv, CriSjChunk* chunk)
	{
		PoolFrame(*chunk)->m_info.m_poolNumber = vmpv->m_count13C;
		criSj_PutChunk(vmpv->m_framePool, 1, chunk);
		++vmpv->m_count130;
	}

	// a frame's number (counted from the offset), its movie and its time
	static void crivmpv_SetFrameTime(CriVmpv* vmpv, CriMvFrameInfo* info)
	{
		int number = vmpv->m_count128;
		if (0 < vmpv->m_frameOffset)
		{
			number += vmpv->m_frameOffset;
		}
		number += static_cast<int>(info->m_poolNumber);
		info->m_frameId = number;
		info->m_concatIndex = crivmpv_GetConcatIndex(vmpv, static_cast<unsigned int>(number));
		info->m_time = static_cast<unsigned __int64>(static_cast<unsigned int>(vmpv->m_count134 + number)) * 1000;
	}

	// the colour-space flag of the picture's user data ("<SUDPS_>" .. 'C')
	int retrieveCscFlag(const char* data, int len)
	{
		const char tag[] = "<SUDPS_>";
		if (len < 0x18)
		{
			return 0;
		}
		for (unsigned int i = 0; i < 8; ++i)
		{
			if (data[4 + i] != tag[i])
			{
				return 0;
			}
		}
		return data[0x17] == 'C';
	}

	void crivmpv_SetFrameOffset(CriVmpv* vmpv, int offset, int count)
	{
		vmpv->m_frameOffset = offset;
		vmpv->m_frameOffsetCount = count;
	}

	void crivmpv_occurUserError(void* object, const char* message, unsigned int code)
	{
		criErr_NotifyAll(0, message, code, 0, object);
	}

	void crivmpv_ErrorFunc(void*, int)
	{
		criErr_NotifyAll(0, "E07111401M : An error occurred while decoding picture data in MPV module.", 0, 0, 0);
	}

	int createMpvHn(CriVmpv* vmpv)
	{
		MpvDecoder* const mpv = MPV_Create();
		vmpv->m_mpv = mpv;
		if (mpv == 0)
		{
			criErr_NotifyAll(0, "E05070103M : Can't create MPV handle.", 0, 0, 0);
			vmpv->m_state = 4;
			return 0;
		}
		MPV_SetCond(mpv, 6, 3);
		MPV_SetCond(mpv, 1, 0);
		MPV_SetErrFunc(mpv, crivmpv_ErrorFunc, 0);
		return 1;
	}

	// the next chunk of the input: a picture (with its second part when it wraps around) moved to
	// the decoding lane; the sequence header handed to the callback (+0x190); the end of a movie
	// (the end callback +0x198, or the next movie of a concatenation counted); metadata passed on
	int supplyPictureData(CriVmpv* vmpv)
	{
		int result = 0;
		if (criSj_GetTotalSize(vmpv->m_input, 1) == 0)
		{
			return 0;
		}
		CriSjChunk chunk;
		criSj_GetChunk(vmpv->m_input, 1, -1, &chunk);
		CriSjChunk next;
		next.m_data = 0;
		CriUsfHeader header;
		criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header);
		const unsigned char type = header.m_type;
		CriUsfHeader second;
		switch (type)
		{
		case 0:
			vmpv->m_count140 = 3;
			if (isLoopBackChunk(&chunk) == 0)
			{
				criSj_PutChunk(vmpv->m_input, 2, &chunk);
				++vmpv->m_numPictureData;
				++vmpv->m_count124;
				result = 1;
			}
			else
			{
				if (criSj_GetTotalSize(vmpv->m_input, 1) == 0)
				{
					criSj_UngetChunk(vmpv->m_input, 1, &chunk);
					return 0;
				}
				criSj_GetChunk(vmpv->m_input, 1, -1, &next);
				criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &second);
				if ((next.m_size + chunk.m_size) < second.m_size + 8)
				{
					criErr_NotifyAll(0, "E07111401M : Video chunk might not be demuxed properly..\n", 0, 0, 0);
					++vmpv->m_numPictureData;
					++vmpv->m_count124;
					result = 1;
				}
				else
				{
					criSj_PutChunk(vmpv->m_input, 2, &chunk);
					criSj_PutChunk(vmpv->m_input, 2, &next);
					++vmpv->m_numPictureData;
					++vmpv->m_count124;
					result = 1;
				}
			}
			break;
		case 1:
		{
			vmpv->m_count140 = 1;
			const CrivmpvSequenceFn callback = vmpv->m_sequenceCallback;
			if (callback != 0 && callback(vmpv->m_sequenceObject, &chunk) != 1)
			{
				criSj_UngetChunk(vmpv->m_input, 1, &chunk);
				return 0;
			}
			break;
		}
		case 2:
			if (vmpv->m_count140 == 1)
			{
				vmpv->m_count144 = 0;
				const CrivmpvEndFn callback = vmpv->m_endCallback;
				if (callback != 0)
				{
					callback(vmpv->m_endObject);
				}
			}
			if (vmpv->m_count140 == 3)
			{
				updateConcatenateInfo(vmpv);
				++vmpv->m_count148;
			}
			break;
		case 3:
			vmpv->m_count140 = 2;
			if (isLoopBackChunk(&chunk) != 0)
			{
				if (criSj_GetTotalSize(vmpv->m_input, 1) == 0)
				{
					criSj_UngetChunk(vmpv->m_input, 1, &chunk);
					return 0;
				}
				criSj_GetChunk(vmpv->m_input, 1, -1, &next);
				criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &second);
				if ((next.m_size + chunk.m_size) < second.m_size + 8)
				{
					criErr_NotifyAll(0, "E08121601M : Video meta chunk might not be demuxed properly.\n", 0, 0, 0);
				}
			}
			break;
		}
		if (type != 0 && type < 4)
		{
			const int lane = vmpv->m_numPictureData != 0 ? 2 : 0;
			criSj_PutChunk(vmpv->m_input, lane, &chunk);
			if (next.m_data != 0)
			{
				criSj_PutChunk(vmpv->m_input, lane, &next);
			}
		}
		return result;
	}

	// the next decoded frame looked at, its planes described (in the pool's layout); it stays in the
	// pool
	unsigned int crivmpv_PeekFrame(CriVmpv* vmpv, CriMvFrameInfo* info)
	{
		if (vmpv->m_stopRequested == 1 || vmpv->m_state != 2 || criSj_GetTotalSize(vmpv->m_framePool, 1) == 0)
		{
			return 0;
		}
		CriSjChunk chunk;
		criSj_GetChunk(vmpv->m_framePool, 1, -1, &chunk);
		if (chunk.m_data == 0)
		{
			return 0;
		}
		const CrivmpvFrameInfo* const frame = PoolFrame(chunk);
		*info = frame->m_info;
		crivmpv_SetFrameTime(vmpv, info);
		const unsigned int width = info->m_width;
		const unsigned int height = info->m_height;
		const unsigned int aligned = (width + 0xF) / 0x10 * 0x10;
		const unsigned int lumaColumns = (aligned + 0x7F) / 0x80;
		const unsigned int chromaColumns = (aligned / 2 + 0x7F) / 0x80;
		const unsigned int rows = (height + 0x1F) >> 5;
		info->m_planes[0].m_pitch = static_cast<unsigned int>(static_cast<short>(lumaColumns << 7));
		const int chromaPitch = static_cast<short>(chromaColumns << 7);
		const unsigned int image = info->m_imageAddress;
		const unsigned int cb = rows * lumaColumns * 0x1000 + image;
		info->m_planes[1].m_address = cb;
		info->m_planes[0].m_width = width;
		info->m_planes[0].m_height = height;
		info->m_planes[2].m_address = rows * 0x20 / 2 * chromaColumns * 0x80 + cb;
		info->m_numPlanes = 3;
		info->m_planes[0].m_address = image;
		info->m_planes[1].m_width = width >> 1;
		info->m_planes[1].m_height = height >> 1;
		info->m_planes[1].m_pitch = static_cast<unsigned int>(chromaPitch);
		info->m_planes[2].m_width = width >> 1;
		info->m_planes[2].m_height = height >> 1;
		info->m_planes[2].m_pitch = static_cast<unsigned int>(chromaPitch);
		criSj_UngetChunk(vmpv->m_framePool, 1, &chunk);
		return image;
	}

	// the next decoded frame held for the caller, its planes described (in the pool's layout)
	unsigned int crivmpv_HoldFrame(CriVmpv* vmpv, CriMvFrameInfo* info)
	{
		if (vmpv->m_stopRequested != 1 && vmpv->m_state == 2 && criSj_GetTotalSize(vmpv->m_framePool, 1) != 0 && vmpv->m_pending.m_data == 0)
		{
			CriSjChunk chunk;
			criSj_GetChunk(vmpv->m_framePool, 1, -1, &chunk);
			if (chunk.m_data != 0)
			{
				const CrivmpvFrameInfo* const frame = PoolFrame(chunk);
				*info = frame->m_info;
				crivmpv_SetFrameTime(vmpv, info);
				const unsigned int width = info->m_width;
				const unsigned int height = info->m_height;
				const unsigned int aligned = (width + 0xF) / 0x10 * 0x10;
				const unsigned int lumaColumns = (aligned + 0x7F) / 0x80;
				const unsigned int chromaColumns = (aligned / 2 + 0x7F) / 0x80;
				const unsigned int rows = (height + 0x1F) >> 5;
				info->m_planes[0].m_address = info->m_imageAddress;
				info->m_planes[0].m_pitch = static_cast<unsigned int>(static_cast<short>(lumaColumns << 7));
				const int chromaPitch = static_cast<short>(chromaColumns << 7);
				info->m_planes[0].m_width = width;
				info->m_planes[0].m_height = height;
				const unsigned int cb = rows * lumaColumns * 0x1000 + info->m_imageAddress;
				info->m_planes[1].m_pitch = static_cast<unsigned int>(chromaPitch);
				info->m_planes[2].m_pitch = static_cast<unsigned int>(chromaPitch);
				info->m_planes[2].m_address = rows * 0x20 / 2 * chromaColumns * 0x80 + cb;
				info->m_planes[1].m_address = cb;
				info->m_numPlanes = 3;
				info->m_planes[1].m_width = width >> 1;
				info->m_planes[2].m_width = width >> 1;
				info->m_planes[1].m_height = height >> 1;
				info->m_planes[2].m_height = height >> 1;
				++vmpv->m_count128;
				vmpv->m_pending.m_data = chunk.m_data;
				vmpv->m_pending.m_size = chunk.m_size;
				vmpv->m_pendingLane = vmpv->m_frame.m_forward.m_planeY != frame->m_pixels ? 0 : 2;
				return info->m_imageAddress;
			}
		}
		return 0;
	}

	// the next decoded frame looked at (left in the pool)
	unsigned int discardInvalidHoldPool(CriVmpv* vmpv, CriMvAlphaFrameInfo* info)
	{
		if (vmpv->m_stopRequested != 1 && vmpv->m_state == 2 && criSj_GetTotalSize(vmpv->m_framePool, 1) != 0)
		{
			CriSjChunk chunk;
			criSj_GetChunk(vmpv->m_framePool, 1, -1, &chunk);
			if (chunk.m_data == 0)
			{
				return 0;
			}
			CrivmpvFrameInfo* const frame = PoolFrame(chunk);
			crivmpv_SetFrameTime(vmpv, &frame->m_info);
			info->m_poolNumber = frame->m_info.m_poolNumber;
			info->m_frameId = frame->m_info.m_frameId;
			info->m_time = frame->m_info.m_time;
			info->m_imageAddress = frame->m_info.m_imageAddress;
			criSj_UngetChunk(vmpv->m_framePool, 1, &chunk);
			return info->m_imageAddress;
		}
		return 0;
	}

	// the next decoded frame copied row by row to the caller's buffer, then given back to the pool
	// (as the forward reference when it is one); the information describes the copy
	unsigned int crivmpv_CopyFrame(CriVmpv* vmpv, const CriMvPlane* target, CriMvAlphaFrameInfo* info)
	{
		if (vmpv->m_stopRequested == 1 || vmpv->m_state != 2 || criSj_GetTotalSize(vmpv->m_framePool, 1) == 0)
		{
			return 0;
		}
		CriSjChunk chunk;
		criSj_GetChunk(vmpv->m_framePool, 1, -1, &chunk);
		CrivmpvFrameInfo* const frame = PoolFrame(chunk);
		if (frame == 0)
		{
			return 0;
		}
		const int stride = static_cast<short>((((vmpv->m_picAtr.m_width + 0xF) / 16) * 16 + 0x7F) / 128 * 128);
		unsigned int length = static_cast<unsigned int>(stride);
		if (length > target->m_width)
		{
			length = target->m_width;
		}
		const char* source = frame->m_buffer;
		unsigned char* row = target->m_data;
		for (unsigned int rows = target->m_height; rows != 0; --rows)
		{
			memcpy(row, source, length);
			source += stride;
			row += target->m_pitch;
		}
		crivmpv_SetFrameTime(vmpv, &frame->m_info);
		info->m_poolNumber = frame->m_info.m_poolNumber;
		info->m_frameId = frame->m_info.m_frameId;
		info->m_time = frame->m_info.m_time;
		info->m_imagePtr = target->m_data;
		info->m_width = target->m_width;
		info->m_height = target->m_height;
		info->m_hasAlpha = 1;
		++vmpv->m_count128;
		if (vmpv->m_frame.m_forward.m_planeY == frame->m_pixels)
		{
			criSj_PutChunk(vmpv->m_framePool, 2, &chunk);
		}
		else
		{
			criSj_PutChunk(vmpv->m_framePool, 0, &chunk);
		}
		return 1;
	}

	// the next decoded frame held for the caller, described as one buffer
	unsigned int crivmpv_HoldFrameYuv(CriVmpv* vmpv, CriMvAlphaFrameInfo* info)
	{
		if (vmpv->m_stopRequested != 1 && vmpv->m_state == 2 && criSj_GetTotalSize(vmpv->m_framePool, 1) != 0 && vmpv->m_pending.m_data == 0)
		{
			CriSjChunk chunk;
			criSj_GetChunk(vmpv->m_framePool, 1, -1, &chunk);
			CrivmpvFrameInfo* const frame = PoolFrame(chunk);
			if (frame == 0)
			{
				return 0;
			}
			crivmpv_SetFrameTime(vmpv, &frame->m_info);
			info->m_frameId = frame->m_info.m_frameId;
			info->m_time = frame->m_info.m_time;
			info->m_imageAddress = frame->m_info.m_imageAddress;
			const unsigned int width = frame->m_info.m_width;
			info->m_width = width;
			info->m_height = frame->m_info.m_height;
			info->m_pitch = static_cast<unsigned int>(static_cast<short>((static_cast<short>(width) + 0xFu & 0xFFF0) + 0x7F & 0xFF80));
			info->m_hasAlpha = 1;
			++vmpv->m_count128;
			vmpv->m_pending.m_data = chunk.m_data;
			vmpv->m_pending.m_size = chunk.m_size;
			vmpv->m_pendingLane = vmpv->m_frame.m_forward.m_planeY != frame->m_pixels ? 0 : 2;
			return info->m_imageAddress;
		}
		return 0;
	}

	// the chunks on the decoding lane that are not pictures given back (with their second parts);
	// how many
	int freeNonContentChunk(CriVmpv* vmpv)
	{
		CriSjObject* const sj = vmpv->m_input;
		int freed = 0;
		if (criSj_GetTotalSize(sj, 2) != 0)
		{
			for (;;)
			{
				CriSjChunk chunk;
				CriSjChunk next;
				next.m_data = 0;
				criSj_GetChunk(sj, 2, -1, &chunk);
				CriUsfHeader header;
				if (criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header) != 0 && header.m_type == 0)
				{
					criSj_UngetChunk(sj, 2, &chunk);
					return freed;
				}
				if (criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header) != 0 && chunk.m_size != header.m_size + 8)
				{
					if (criSj_GetTotalSize(sj, 2) == 0)
					{
						criSj_UngetChunk(sj, 2, &chunk);
						return freed;
					}
					criSj_GetChunk(sj, 2, -1, &next);
					CriUsfHeader second;
					criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &second);
					if ((next.m_size + chunk.m_size) < second.m_size + 8)
					{
						criErr_NotifyAll(0, "E08121602M : Video chunk might not be demuxed properly.\n", 0, 0, 0);
					}
				}
				criSj_PutChunk(sj, 0, &chunk);
				if (next.m_data != 0)
				{
					criSj_PutChunk(sj, 0, &next);
				}
				++freed;
				if (criSj_GetTotalSize(sj, 2) == 0)
				{
					return freed;
				}
			}
		}
		return freed;
	}

	namespace
	{
		// the references for an I or P picture: the backward one becomes the forward one, the frame
		// decoding the backward one
		inline void ShiftReferences(CriVmpv* vmpv, int width, int height)
		{
			PoolLayout layout;
			GetPoolLayout(width, height, layout);
			vmpv->m_frame.m_forward.m_chromaStride = layout.chromaPitch;
			vmpv->m_frame.m_forward.m_planeY = vmpv->m_frame.m_backward.m_planeY;
			unsigned char* const cb = vmpv->m_frame.m_backward.m_planeY + layout.lumaSize;
			vmpv->m_frame.m_forward.m_planeU = cb;
			vmpv->m_frame.m_forward.m_planeV = cb + layout.chromaSize;
			vmpv->m_frame.m_backward.m_chromaStride = layout.chromaPitch;
			unsigned char* const next = layout.lumaSize + vmpv->m_frame.m_workBuffer;
			vmpv->m_frame.m_backward.m_planeU = next;
			vmpv->m_frame.m_backward.m_planeV = layout.chromaSize + next;
			vmpv->m_frame.m_forward.m_lumaStride = layout.lumaPitch;
			vmpv->m_frame.m_backward.m_lumaStride = layout.lumaPitch;
			vmpv->m_frame.m_backward.m_planeY = vmpv->m_frame.m_workBuffer;
			vmpv->m_pPixels = vmpv->m_frame.m_forward.m_planeY;
		}
	}

	// one picture of the decoding lane decoded into a frame of the pool: I and P pictures become the
	// backward reference (the old forward reference, finished, moves to the decoded lane), B
	// pictures go to the decoded lane; pictures that cannot be decoded (B without references,
	// skipped frames) are dropped
	int crivmpv_DecodeOnePictureInPool(CriVmpv* vmpv)
	{
		int skip = 0;
		int flushed = 0;
		int discard = 0;
		const char* message;
		unsigned int code;
		vmpv->m_pPixels = 0;
		if (criSj_GetTotalSize(vmpv->m_input, 2) == 0)
		{
			return 0;
		}
		CriSjChunk chunk;
		criSj_GetChunk(vmpv->m_input, 2, -1, &chunk);
		CriSjChunk contents;
		int contentsSize;
		contents.m_data = criUsfCmn_GetContents(chunk.m_data, chunk.m_size, &contentsSize);
		contents.m_size = static_cast<unsigned int>(contentsSize);
		const unsigned char* const start = MPV_SearchDelim(contents.m_data, contents.m_size, 0x4C);
		if (start == 0)
		{
			criSj_UngetChunk(vmpv->m_input, 2, &contents);
			code = vmpv->m_count12C;
			message = "E06100901M : Failed MPV_SearchDelim().";
			goto failed;
		}
		{
			unsigned char user[0x44];
			MPV_SetPicUsrBuffer(vmpv->m_mpv, user, 0x40);
			CriSjChunk data;
			data.m_size = static_cast<int>(chunk.m_data - start) + chunk.m_size;
			data.m_data = const_cast<unsigned char*>(start);
			int delimiter;
			const SJCK attributes = { data.m_data, static_cast<int>(data.m_size) };
			if (MPV_DecodePicAtr(vmpv->m_mpv, &attributes, &delimiter) != 0)
			{
				criSj_UngetChunk(vmpv->m_input, 2, &contents);
				code = vmpv->m_count12C;
				message = "E06100902M : failed MPV_DecodePicAtr().";
				goto failed;
			}
			if (MPV_GetPicAtr(vmpv->m_mpv, &vmpv->m_picAtr) != 0)
			{
				criSj_UngetChunk(vmpv->m_input, 2, &contents);
				code = vmpv->m_count12C;
				message = "E06100903M : MPV_GetPicAtr().";
				goto failed;
			}
			const int height = vmpv->m_picAtr.m_height;
			const int type = vmpv->m_picAtr.m_pictureType;
			const int width = vmpv->m_picAtr.m_width;
			int userSize;
			MPV_GetPicUsr(vmpv->m_mpv, 0, &userSize);
			const int csc = retrieveCscFlag(reinterpret_cast<const char*>(user), userSize);
			data.m_data += delimiter;
			data.m_size -= delimiter;
			CriSjChunk frame;
			criSj_GetChunk(vmpv->m_framePool, 0, -1, &frame);
			if (frame.m_data == 0)
			{
				criSj_UngetChunk(vmpv->m_input, 2, &contents);
				code = 0;
				message = "E06100904M : Can't get chunk data from frame buffer Sj.";
				goto failed;
			}
			CrivmpvFrameInfo* const pool = PoolFrame(frame);
			vmpv->m_frame.m_workBuffer = pool->m_pixels;
			vmpv->m_frame.m_picAtr = &vmpv->m_picAtr;
			switch (type)
			{
			case 1:
			case 2:
			{
				CriSjChunk reference;
				if (vmpv->m_frame.m_forward.m_planeY == 0)
				{
					if (vmpv->m_frame.m_backward.m_planeY != 0)
					{
						ShiftReferences(vmpv, width, height);
						criSj_GetChunk(vmpv->m_framePool, 3, -1, &reference);
						if (reference.m_data == 0)
						{
							criSj_UngetChunk(vmpv->m_input, 2, &contents);
							code = 0;
							message = "E06100905M : Failed in crivmpv_DecodeOnePictureInPool() [IP-1]";
							goto failed;
						}
						crivmpv_AddDataLineToFramePool(vmpv, &reference);
						++vmpv->m_poolFrameCount;
					}
					else
					{
						if (type == 2)
						{
							skip = 1;
							discard = 1;
							goto decided;
						}
						PoolLayout layout;
						GetPoolLayout(width, height, layout);
						vmpv->m_frame.m_backward.m_lumaStride = layout.lumaPitch;
						vmpv->m_frame.m_backward.m_chromaStride = layout.chromaPitch;
						vmpv->m_frame.m_backward.m_planeY = vmpv->m_frame.m_workBuffer;
						unsigned char* const cb = layout.lumaSize + vmpv->m_frame.m_workBuffer;
						vmpv->m_frame.m_backward.m_planeU = cb;
						vmpv->m_frame.m_backward.m_planeV = layout.chromaSize + cb;
						vmpv->m_pPixels = 0;
					}
				}
				else
				{
					ShiftReferences(vmpv, width, height);
					if (criSj_GetTotalSize(vmpv->m_framePool, 2) != 0)
					{
						criSj_GetChunk(vmpv->m_framePool, 2, -1, &reference);
						if (reference.m_data == 0)
						{
							criSj_UngetChunk(vmpv->m_input, 2, &contents);
							code = 0;
							message = "E06100906M : Failed in crivmpv_DecodeOnePictureInPool() [IP-2a]";
							goto failed;
						}
						criSj_PutChunk(vmpv->m_framePool, 0, &reference);
					}
					criSj_GetChunk(vmpv->m_framePool, 3, -1, &reference);
					if (reference.m_data == 0)
					{
						criSj_UngetChunk(vmpv->m_input, 2, &contents);
						code = 0;
						message = "E06100907M : Failed in crivmpv_DecodeOnePictureInPool() [IP-2b]";
						goto failed;
					}
					crivmpv_AddDataLineToFramePool(vmpv, &reference);
					++vmpv->m_poolFrameCount;
				}
				criSj_PutChunk(vmpv->m_framePool, 3, &frame);
				break;
			}
			case 3:
				if (vmpv->m_frame.m_backward.m_planeY == 0 || vmpv->m_frame.m_forward.m_planeY == 0)
				{
					skip = 1;
					if (vmpv->m_frame.m_backward.m_planeY != 0 || vmpv->m_frame.m_forward.m_planeY != 0)
					{
						++vmpv->m_poolFrameCount;
					}
					else
					{
						discard = 1;
					}
				}
				else
				{
					vmpv->m_pPixels = pool->m_pixels;
					++vmpv->m_poolFrameCount;
				}
				break;
			default:
				criSj_UngetChunk(vmpv->m_input, 2, &contents);
				code = 0;
				message = "E06100908M : Found D Picture.";
				goto failed;
			}
		decided:
			if (vmpv->m_count138 != 0 && type == 3)
			{
				skip = 1;
				flushed = 1;
			}
			const int skipping = vmpv->m_frameOffsetCount + vmpv->m_frameOffset;
			if ((0 < skipping && type == 3 && vmpv->m_poolFrameCount - 1 + vmpv->m_frameOffset < skipping) || skip == 1)
			{
				criSj_UngetChunk(vmpv->m_framePool, 0, &frame);
				criSj_PutChunk(vmpv->m_input, 0, &chunk);
				if (isLoopBackChunk(&chunk) != 0)
				{
					CriSjChunk loop;
					criSj_GetChunk(vmpv->m_input, 2, -1, &loop);
					criSj_PutChunk(vmpv->m_input, 0, &loop);
				}
				--vmpv->m_numPictureData;
				if (discard == 1)
				{
					--vmpv->m_count124;
					freeNonContentChunk(vmpv);
					return 0;
				}
				++vmpv->m_count13C;
				if (flushed == 1)
				{
					--vmpv->m_count138;
				}
				freeNonContentChunk(vmpv);
				return 0;
			}
			CriSjChunk loop;
			CriSjChunk second;
			int used = 0;
			int result;
			if (isLoopBackChunk(&chunk) == 0)
			{
				second.m_size = 0;
				second.m_data = 0;
				result = decodeFrmUsingSjrbf(vmpv, &data, 0, &used, &vmpv->m_frame);
			}
			else
			{
				criSj_GetChunk(vmpv->m_input, 2, -1, &loop);
				second.m_data = loop.m_data;
				second.m_size = loop.m_size;
				result = decodeFrmUsingSjrbf(vmpv, &data, &second, &used, &vmpv->m_frame);
			}
			if (result == 0)
			{
				++vmpv->m_count12C;
				pool->m_info.m_imagePtr = vmpv->m_frame.m_workBuffer;
				pool->m_info.m_frameId = 0;
				pool->m_info.m_width = vmpv->m_picAtr.m_width;
				pool->m_info.m_height = vmpv->m_picAtr.m_height;
				pool->m_info.m_pitch = vmpv->m_framerate;
				pool->m_info.m_time = 0;
				pool->m_info.m_timeUnit = static_cast<unsigned int>(vmpv->m_framerate);
				pool->m_info.m_unknown7C = 0;
				pool->m_info.m_cscFlag = csc;
				data.m_data += used;
				data.m_size -= used;
				if (3u < data.m_size && MPV_SearchDelim(data.m_data, data.m_size, 0x80) != 0)
				{
					vmpv->m_count144 = 1;
				}
				if (type == 3)
				{
					crivmpv_AddDataLineToFramePool(vmpv, &frame);
				}
				criSj_PutChunk(vmpv->m_input, 0, &chunk);
				if (isLoopBackChunk(&chunk) != 0)
				{
					loop.m_data = second.m_data;
					loop.m_size = second.m_size;
					criSj_PutChunk(vmpv->m_input, 0, &loop);
				}
				--vmpv->m_numPictureData;
				freeNonContentChunk(vmpv);
				return 1;
			}
			criSj_UngetChunk(vmpv->m_input, 2, &contents);
			code = 0;
			message = "E06100909M : Failed MPV_DecodeFrm().";
		}
	failed:
		criErr_NotifyAll(0, message, code, 0, 0);
		vmpv->m_state = 4;
		return 0;
	}

	// at the end of the stream the backward reference finished: moved to the decoded lane, the
	// forward reference freed
	void crivmpv_FlushReferencePictureInPool(CriVmpv* vmpv)
	{
		unsigned char* const reference = vmpv->m_frame.m_backward.m_planeY;
		if (reference != 0)
		{
			vmpv->m_frame.m_forward.m_planeY = reference;
			vmpv->m_frame.m_forward.m_planeU = reference;
			vmpv->m_frame.m_forward.m_planeV = reference;
			vmpv->m_frame.m_forward.m_lumaStride = 0;
			vmpv->m_frame.m_forward.m_chromaStride = 0;
			vmpv->m_pPixels = reference;
			vmpv->m_frame.m_backward.m_planeY = 0;
			CriSjChunk backward;
			criSj_GetChunk(vmpv->m_framePool, 3, -1, &backward);
			if (backward.m_data == 0)
			{
				criErr_NotifyAll(0, "E06100910M : Failed in crivmpv_FlushReferencePictureInPool()", 0, 0, 0);
				vmpv->m_state = 4;
				return;
			}
			PoolFrame(backward)->m_info.m_poolNumber = vmpv->m_count13C;
			criSj_PutChunk(vmpv->m_framePool, 1, &backward);
			++vmpv->m_count130;
			vmpv->m_frame.m_forward.m_planeY = 0;
			CriSjChunk forward;
			criSj_GetChunk(vmpv->m_framePool, 2, -1, &forward);
			if (forward.m_data != 0)
			{
				criSj_PutChunk(vmpv->m_framePool, 0, &forward);
			}
		}
	}

	// the next decoded frame copied into the caller's planes, with its information
	int criVmpv_GetFramePointer(CriVmpv* vmpv, const CriMvPlane* planes, CriMvFrameInfo* info)
	{
		if (vmpv->m_stopRequested != 1 && vmpv->m_state == 2 && criSj_GetTotalSize(vmpv->m_framePool, 1) != 0)
		{
			CriSjChunk chunk;
			criSj_GetChunk(vmpv->m_framePool, 1, -1, &chunk);
			const CrivmpvFrameInfo* const frame = PoolFrame(chunk);
			if (frame != 0)
			{
				crivmpv_CopyFrameToPlanes(vmpv, planes, frame->m_buffer);
				*info = frame->m_info;
				crivmpv_SetFrameTime(vmpv, info);
				info->m_numPlanes = 3;
				for (int i = 0; i < 3; ++i)
				{
					info->m_planes[i] = planes[i];
				}
				++vmpv->m_count128;
				if (vmpv->m_frame.m_forward.m_planeY == frame->m_pixels)
				{
					criSj_PutChunk(vmpv->m_framePool, 2, &chunk);
				}
				else
				{
					criSj_PutChunk(vmpv->m_framePool, 0, &chunk);
				}
				return 1;
			}
		}
		return 0;
	}

	// a video decoder (0x1BC bytes from the heap given): the MPV decoder, the input joint, the frame
	// pool (two more frames than asked for, three by default) and its joint, the ring buffer joint
	// over the read buffer given
	CriVmpv* criVmpv_Create(_criheap_struct* heap, int width, int height, int frames, void* buffer, int size, int extra)
	{
		if (heap == 0)
		{
			return 0;
		}
		CriVmpv* const vmpv = static_cast<CriVmpv*>(criHeap_AllocFix(heap, 0x1BC, "CriVmpv: HnObj", 4));
		if (vmpv == 0)
		{
			criErr_NotifyAll(0, "E05070701M : Can't allocate vmpv handle object memory.", 0x1BC, 0, 0);
			return 0;
		}
		memset(vmpv, 0, 0x1BC);
		vmpv->m_heap = heap;
		if (createMpvHn(vmpv) != 1)
		{
			criVmpv_Destroy(vmpv);
			return 0;
		}
		CriSjObject* const input = criSj_CreateUniversal(heap, 0, 0x20);
		vmpv->m_input = input;
		if (input == 0)
		{
			criErr_NotifyAll(0, "E05070702M : Can't create SJ for input video.", 0, 0, 0);
			criVmpv_Destroy(vmpv);
			return 0;
		}
		vmpv->m_width = width;
		vmpv->m_height = height;
		if (frames == 0)
		{
			vmpv->m_frameCount = 3;
		}
		else
		{
			vmpv->m_frameCount = frames + 2;
		}
		const unsigned int aligned = (width + 0xFu) / 0x10 * 0x10;
		const unsigned int rows = (height + 0x1Fu) >> 5;
		vmpv->m_frames = vmpv->m_frameCount;
		vmpv->m_framerate = 0x7512;
		vmpv->m_frameSize = ((((aligned >> 1) + 0x7F) >> 7) * (rows * 0x20 / 2) + ((aligned + 0x7F) >> 7) * rows * 0x10) * 0x100;
		vmpv->m_frameInfoSize = 0x98;
		void* const pool = criHeap_AllocFix(heap, vmpv->m_frameCount * 0x98, "CriVmpv: FrmPoolInfoAry", 4);
		vmpv->m_frameInfos = static_cast<CrivmpvFrameInfo*>(pool);
		if (pool == 0)
		{
			crivmpv_occurUserError(0, "E05092801M : Can't allocate frame pool info array memory.", vmpv->m_frameInfoSize * vmpv->m_frames);
			criVmpv_Destroy(vmpv);
			return 0;
		}
		memset(pool, 0, vmpv->m_frameInfoSize * vmpv->m_frames);
		const char* message;
		unsigned int code;
		for (unsigned int i = 0; i < vmpv->m_frames; ++i)
		{
			vmpv->m_frameInfos[i].m_buffer = static_cast<char*>(criHeap_AllocFix(heap, vmpv->m_frameSize, "CriVmpv: FrmPoolBuf", 0x800));
			CrivmpvFrameInfo* const entry = &vmpv->m_frameInfos[i];
			if (entry->m_buffer == 0)
			{
				code = vmpv->m_frameSize;
				message = "E05070902M : Can't allocate frame pool memory.";
				goto failed;
			}
			entry->m_size = vmpv->m_frameSize;
		}
		{
			CriSjObject* const sj = criSj_CreateUniversal(heap, 0, vmpv->m_frames);
			vmpv->m_framePool = sj;
			if (sj != 0)
			{
				vmpv->m_pPixels = 0;
				vmpv->m_count148 = 0;
				for (int i = 0; i < 8; ++i)
				{
					vmpv->m_concat[i].m_movie = 0;
					vmpv->m_concat[i].m_firstFrame = 0;
				}
				if (buffer == 0)
				{
					vmpv->m_ringBuffer = 0;
				}
				else
				{
					vmpv->m_ringBuffer = SJRBF_Create(buffer, size, extra);
				}
				vmpv->m_bufferExtra = extra;
				vmpv->m_bufferSize = size;
				vmpv->m_buffer = static_cast<unsigned char*>(buffer);
				vmpv->m_frameOffset = 0;
				vmpv->m_frameOffsetCount = 0;
				vmpv->m_state = 0;
				vmpv->m_created = 1;
				return vmpv;
			}
			code = 0;
			message = "E05070903M : Can't create frame pool SJ.";
		}
	failed:
		criErr_NotifyAll(0, message, code, 0, 0);
		criVmpv_Destroy(vmpv);
		return 0;
	}

	const CriVdecInterface* criVmpv_GetInterface()
	{
		g_criVmpv_VersionString = "\ncriVmpv/PCx86 Ver.1.39 Build:Mar 20 2009 19:32:58\n\0Append: MSC1400\n";
		return &g_criVmpv_Interface;
	}

	const CriVdecAlphaInterface* criVmpv_GetAlphaInterface()
	{
		return &g_criVmpv_AlphaInterface;
	}
}  // extern "C"

// table slot: one server step. A requested stop finishes (unless held by +0x18), pictures are
// supplied until three are queued or the supply has ended, and the player finishes when the
// supply has ended and every picture has been counted out.
void crivmpv_Execute(CriVmpv* vmpv)
{
	if (vmpv->m_stopRequested == 1)
	{
		if (vmpv->m_isDecoding == 1)
		{
			return;
		}
		criVmpv_StopComplete(vmpv);
		vmpv->m_state = 0;
		vmpv->m_stopRequested = 0;
	}
	if (vmpv->m_state == 1 || vmpv->m_state == 2)
	{
		supplyPictureData(vmpv);
	}
	if (vmpv->m_state == 1 && (vmpv->m_numPictureData >= 3 || vmpv->m_supplyTerminated == 1))
	{
		vmpv->m_state = 2;
	}
	if (vmpv->m_state == 2 && vmpv->m_supplyTerminated == 1 &&
		static_cast<unsigned int>(vmpv->m_count124) <= static_cast<unsigned int>(vmpv->m_count13C + vmpv->m_count128))
	{
		vmpv->m_state = 3;
	}
}

// with a free frame: one picture from the pool, or, the input being finished and empty, the reference
// pictures still held back
int criVmpv_DecodeStep(CriVmpv* vmpv)
{
	int result = 0;
	if (vmpv == 0 || vmpv->m_stopRequested == 1 || vmpv->m_state != 2)
	{
		return 0;
	}
	if (criSj_GetTotalSize(vmpv->m_framePool, 0) == 0)
	{
		return 0;
	}
	vmpv->m_isDecoding = 1;
	if (vmpv->m_numPictureData == 0 && vmpv->m_supplyTerminated == 1 && criSj_GetTotalSize(vmpv->m_input, 1) == 0
		&& static_cast<unsigned int>(vmpv->m_count128) < static_cast<unsigned int>(vmpv->m_count12C))
	{
		crivmpv_FlushReferencePictureInPool(vmpv);
	}
	else
	{
		result = crivmpv_DecodeOnePictureInPool(vmpv);
	}
	vmpv->m_isDecoding = 0;
	return result;
}

extern "C"
{
	// criVmpv's decoder interface (criVmpv_GetInterface)
	CriVdecInterface g_criVmpv_Interface =
	{
		&criVmpv_Initialize,
		&criVmpv_Finalize,
		&criVmpv_Create,
		&criVmpv_Destroy,
		&criVmpv_GetInputSj,
		&criVmpv_GetStatus,
		&crivmpv_Execute,
		&criVmpv_DecodeStep,
		&criVmpv_SkipFrame,
		&crivmpv_Reset,
		&crivmpv_RequestStop,
		&criVmpv_TerminateSupply,
		&criVmpv_GetNumPictureData,
		&criVmpv_GetNumDecPool,
		&crivmpv_PeekFrame,
		0,                                    // m_getFrameBuffer
		&criVmpv_GetFramePointer,
		&crivmpv_HoldFrame,
		&crivmpv_ReleaseHeldFrame,
		&criVmpv_GetVideoParameter,
		&crivmpv_GetConcatTime,
		&crivmpv_GetFramePoolSizes,
		&criVmpv_SetFramerate,
		0                                     // m_setSeekPosition
	};    // 0x00BBCF60

	// the alpha channel decoder's interface (criVmpv_GetAlphaInterface)
	CriVdecAlphaInterface g_criVmpv_AlphaInterface =
	{
		&criVmpv_Initialize,
		&criVmpv_Finalize,
		&criVmpv_Create,
		&criVmpv_Destroy,
		&criVmpv_GetInputSj,
		&criVmpv_GetStatus,
		&crivmpv_Execute,
		&criVmpv_DecodeStep,
		&criVmpv_SkipFrame,
		&crivmpv_Reset,
		&crivmpv_RequestStop,
		&criVmpv_TerminateSupply,
		&criVmpv_GetNumDecPool,
		&discardInvalidHoldPool,
		&crivmpv_CopyFrame,
		0,                                    // m_getFrameBuffer
		&crivmpv_HoldFrameYuv,
		&criVmpv_ReleaseAlphaFramePointer
	};    // 0x00BBCFC0
}
