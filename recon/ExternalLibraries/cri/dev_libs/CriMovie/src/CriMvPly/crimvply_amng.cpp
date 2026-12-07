// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists. Several functions take arguments in registers in the
// original (whole-program optimisation); here they are ordinary parameters.
//
// The manager (0x20 bytes): two audio decoders (the main track, the center voice / sub audio),
// their count (+0x8), the input joint (+0x10), the chunks one decoder may run ahead (+0x14), the
// header callback (+0x18 / +0x1C).
// An audio decoder (0x60 bytes): in use, 'AFS@', its track, the ADX decoder (+0xC), its channels
// (+0x10), its samples per block (+0x14), the input joint (+0x18), an output joint per channel
// (+0x1C ..), paused (+0x5C).
// The player's fields used: +0x8 stopped, +0x10 the input ended, +0x8B8 the audio's rate,
// +0xB68 float output, +0xB6C a sample's size, +0xB98 the samples to skip, +0xBAC skipped.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriMvPlayer.h"
#include "CriMvPlyAmng.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriUsf/CriUsfHeader.h"
#include <string.h>
#include <mmintrin.h>
#include <math.h>

extern "C"
{
	int g_criMvPlyAmng_InAdecExecute;                                // 0x00CDA4A4

	void criMvPlyAmng_DestroyAudioDecoder(CriMvPlyAmngObj* amng, _criheap_struct* heap, int track);
	unsigned int criMvPlyAdec_GetDataSizeWave(CriMvPlyAdecObj* adec, CriMvPlayer* player, unsigned int channels);
	void mvPlyAdec_StopAudioDecoder(const CriMvPlyAdecObj* adec);
}

extern "C"
{
	void criMvPlyAmng_Initialize()
	{
		criAdec_Initialize();
	}

	// nothing to finalize in this version
	void criMvPlyAmng_Finalize()
	{
	}

	// an audio decoder of the manager destroyed with its output joints
	void criMvPlyAmng_DestroyAudioDecoder(CriMvPlyAmngObj* amng, _criheap_struct* heap, int track)
	{
		if (amng != 0 && heap != 0)
		{
			CriMvPlyAdecObj* const adec = amng->m_pAdec[track];
			if (adec != 0)
			{
				if (adec->m_pDecoder != 0)
				{
					criAdec_Destroy(adec->m_pDecoder);
					adec->m_pDecoder = 0;
				}
				for (unsigned int i = 0; i < adec->m_numChannels; ++i)
				{
					if (adec->m_pOutputSj[i] != 0)
					{
						criSj_Destroy(adec->m_pOutputSj[i]);
						adec->m_pOutputSj[i] = 0;
					}
				}
				criHeap_Free(heap, adec);
				amng->m_pAdec[track] = 0;
			}
		}
	}

	// the samples every channel asked for has decoded (the fewest)
	unsigned int criMvPlyAdec_GetDataSizeWave(CriMvPlyAdecObj* adec, CriMvPlayer* player, unsigned int channels)
	{
		if (adec != 0 && adec->m_pDecoder != 0 && adec->m_inUse != 0)
		{
			if (channels > adec->m_numChannels)
			{
				crimvply_occurUserError(player, "E05063028M : Requested audio channel number is too many", channels);
			}
			if (player->m_stopRequested != 1)
			{
				const int status = criMvPly_GetStatus(player);
				if (status == 5 || status == 4)
				{
					unsigned int samples = static_cast<unsigned int>(criSj_GetTotalSize(adec->m_pOutputSj[0], 1)) / player->m_audioSampleBytes;
					for (unsigned int i = 1; i < channels; ++i)
					{
						const unsigned int other = static_cast<unsigned int>(criSj_GetTotalSize(adec->m_pOutputSj[i], 1)) / player->m_audioSampleBytes;
						if (other < samples)
						{
							samples = other;
						}
					}
					return samples;
				}
			}
		}
		return 0;
	}

	// the ADX decoder run (an error state stops the player)
	void mvPlyAdec_ExecuteHandleAudioServer(CriMvPlyAdecObj* adec)
	{
		if (adec != 0 && adec->m_inUse != 0)
		{
			CriAdec* const decoder = adec->m_pDecoder;
			if (decoder != 0)
			{
				if (criAdec_GetStatus(decoder) == 4)
				{
					crimvply_transitErrorState(0, "Status of Adec is ERROR.");
					return;
				}
				g_criMvPlyAmng_InAdecExecute = 1;
				criAdec_Execute(decoder);
				g_criMvPlyAmng_InAdecExecute = 0;
			}
		}
	}

	// the samples to give: those decoded, at most those asked for
	unsigned int mvPlyAdec_decideOutputSamples(CriMvPlyAdecObj* adec, CriMvPlayer* player, unsigned int channels, unsigned int samples)
	{
		if (adec != 0 && adec->m_pDecoder != 0 && adec->m_inUse != 0)
		{
			if (adec->m_numChannels < channels)
			{
				crimvply_occurUserError(player, "E05063028M : Requested audio channel number is too many.", channels);
			}
			else if (player->m_stopRequested != 1)
			{
				const int status = criMvPly_GetStatus(player);
				if (status == 5 || status == 4)
				{
					const unsigned int decoded = criMvPlyAdec_GetDataSizeWave(adec, player, channels);
					if (decoded <= samples)
					{
						return decoded;
					}
					return samples;
				}
			}
		}
		return 0;
	}

	void criMvPlyAmng_Destroy(CriMvPlyAmngObj* amng, _criheap_struct* heap)
	{
		for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
		{
			if (amng->m_pAdec[i] != 0)
			{
				criMvPlyAmng_DestroyAudioDecoder(amng, heap, i);
			}
		}
		if (amng->m_pInputSj != 0)
		{
			criSj_Destroy(amng->m_pInputSj);
			amng->m_pInputSj = 0;
		}
		criHeap_Free(heap, amng);
	}

	// an audio decoder (0x60 bytes) for the track: the ADX decoder on the manager's input, an output
	// joint for each channel (sized for 0xC80 samples a second and a block, with 0x840 samples of
	// slack)
	int criMvPlyAmng_CreateAudioDecoder(CriMvPlyAmngObj* amng, CriMvPlayer* player, _criheap_struct* heap, const CriMvAudioHeader* track, int number, int slot)
	{
		if (player->m_header.m_audio[number].m_channels == 0)
		{
			return 0;
		}
		CriMvPlyAdecObj* const adec = static_cast<CriMvPlyAdecObj*>(criHeap_AllocFix(heap, 0x60, "CriMvPly: CriMvPlyAdecObj", 4));
		amng->m_pAdec[slot] = adec;
		if (adec == 0)
		{
			criMvPlyAmng_DestroyAudioDecoder(amng, heap, slot);
			crimvply_occurUserError(player, "E07090702M : Can't allocate CriMvPlyAdec handle.", 4);
			return 0;
		}
		memset(adec, 0, 0x60);
		adec->m_track = static_cast<unsigned int>(number);
		adec->m_inUse = 1;
		adec->m_paused = 0;
		adec->m_id = 0x40534641;
		const unsigned int channels = track->m_channels;
		adec->m_numChannels = channels;
		adec->m_samplesPerBlock = track->m_indexSize;
		CriAdec* decoder;
		if (player->m_audioMode == 0)
		{
			decoder = criAdec_Create(heap, channels, 0);
		}
		else
		{
			decoder = criAdec_Create(heap, channels, 1);
		}
		adec->m_pDecoder = decoder;
		if (decoder == 0)
		{
			criMvPlyAmng_DestroyAudioDecoder(amng, heap, slot);
			crivmpv_occurUserError(player, "E05063014M : Can't create Audio decoder.", 0);
			return 0;
		}
		criAdec_AttachAdxCodec(decoder);
		adec->m_pInputSj = amng->m_pInputSj;
		for (unsigned int i = 0; i < adec->m_numChannels; ++i)
		{
			const int sample = player->m_audioSampleBytes;
			const int size = (static_cast<unsigned int>(sample * 0xC80) / track->m_channels + track->m_indexSize) * sample;
			adec->m_outputBufferSize[i] = sample * 0x840 + size;
			CriSjObject* const sj = criSj_CreateRingBuffer(heap, size, sample * 0x840, 4, "CriMvPly: AoutBuf");
			adec->m_pOutputSj[i] = sj;
			if (sj == 0)
			{
				criMvPlyAmng_DestroyAudioDecoder(amng, heap, slot);
				crivmpv_occurUserError(player, "E05063018M : Can't create SJ for output audio.", 0);
				return 0;
			}
		}
		criAdec_SetInputSj(decoder, adec->m_pInputSj);
		for (unsigned int i = 0; i < adec->m_numChannels; ++i)
		{
			criAdec_SetOutputSj(decoder, i, adec->m_pOutputSj[i]);
		}
		++amng->m_numAdec;
		return 1;
	}

	// the demultiplexer's audio sent to the manager's input, the decoders started (with a dummy
	// header when samples are to be skipped)
	void mvPlyAdec_StartAudioDecoder(CriMvPlyAmngObj* amng, CriMvPlayer* player)
	{
		if (amng->m_pAdec[0] != 0)
		{
			criMvPly_SetDemuxOutputSj(player, amng->m_pInputSj, amng->m_pAdec[0]->m_id, -1);
		}
		for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
		{
			CriMvPlyAdecObj* adec = amng->m_pAdec[i];
			if (player != 0 && adec != 0)
			{
				adec->m_paused = 0;
				if (adec->m_inUse != 0)
				{
					if (adec->m_pInputSj == 0)
					{
						crivmpv_occurUserError(player, "E05063023M : Don't have input SJ for Audio decoder.", 0);
					}
					criAdec_Start(adec->m_pDecoder);
				}
			}
			if (0 < player->m_startFrame)
			{
				adec = amng->m_pAdec[i];
				if (adec != 0 && adec->m_inUse != 0)
				{
					criAdec_InsertDummyHeader(adec->m_pDecoder, player->m_params.audio_prm[adec->m_track].m_channels, player->m_params.audio_prm[adec->m_track].m_samplingRate, player->m_params.audio_prm[adec->m_track].m_totalSamples);
				}
			}
		}
	}

	void criMvPlyAmng_Stop(CriMvPlyAmngObj* amng)
	{
		for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
		{
			mvPlyAdec_StopAudioDecoder(amng->m_pAdec[i]);
		}
	}

	void criMvPlyAmng_ResetAudioSj(CriMvPlyAmngObj* amng)
	{
		if (amng != 0)
		{
			if (amng->m_pInputSj != 0)
			{
				criSj_Reset(amng->m_pInputSj);
			}
			for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
			{
				const CriMvPlyAdecObj* const adec = amng->m_pAdec[i];
				if (adec != 0)
				{
					for (unsigned int j = 0; j < adec->m_numChannels; ++j)
					{
						if (adec->m_pOutputSj[j] != 0)
						{
							criSj_Reset(adec->m_pOutputSj[j]);
						}
					}
				}
			}
		}
	}

	void criMvPlyAmng_Pause(CriMvPlyAmngObj* amng)
	{
		if (amng != 0)
		{
			for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
			{
				CriMvPlyAdecObj* const adec = amng->m_pAdec[i];
				if (adec != 0 && adec->m_inUse != 0)
				{
					adec->m_paused = 1;
					criAdec_SetInputEnd(adec->m_pDecoder);
				}
			}
		}
	}

	// an audio chunk of a track: left on the input for its decoder, which is run; 1 once a decoder
	// has run more than the chunks allowed ahead of another, else 2 (none for the track: given back)
	int criMvPlyAmng_DecodeChunk(CriMvPlyAmngObj* amng, CriSjChunk* chunk, unsigned int* counts, int track)
	{
		for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
		{
			if (track == amng->m_pAdec[i]->m_track)
			{
				int result = 1;
				criSj_UngetChunk(amng->m_pInputSj, 1, chunk);
				CriMvPlyAdecObj* const adec = amng->m_pAdec[i];
				if (adec != 0 && adec->m_inUse != 0)
				{
					CriAdec* const decoder = adec->m_pDecoder;
					if (decoder != 0)
					{
						if (criAdec_GetStatus(decoder) == 4)
						{
							crimvply_transitErrorState(0, "Status of Adec is ERROR.");
						}
						else
						{
							g_criMvPlyAmng_InAdecExecute = 1;
							criAdec_Execute(decoder);
							g_criMvPlyAmng_InAdecExecute = 0;
						}
					}
				}
				++counts[i];
				for (int j = 0; j < static_cast<int>(amng->m_numAdec); ++j)
				{
					const unsigned int count = counts[j];
					if (count < amng->m_maxChunksAhead)
					{
						result = 2;
					}
					if (amng->m_maxChunksAhead + 1 <= count)
					{
						return 1;
					}
				}
				return result;
			}
		}
		criSj_PutChunk(amng->m_pInputSj, 0, chunk);
		return 2;
	}

	// the audio chunks of the manager's input: headers to the callback (+0x18), audio decoded (the
	// chunks before the samples to skip dropped), the rest dropped; the paused decoders run once the
	// input is empty
	void criMvPlyAmng_ExecuteAudioServer(CriMvPlyAmngObj* amng, CriMvPlayer* player)
	{
		CriSjObject* const sj = amng->m_pInputSj;
		unsigned int counts[2];
		counts[0] = 0;
		counts[1] = 0;
		int waiting = criSj_GetTotalSize(sj, 1);
		for (;;)
		{
			if (waiting == 0)
			{
				if (criSj_GetTotalSize(sj, 1) == 0)
				{
					for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
					{
						if (amng->m_pAdec[i]->m_paused == 1)
						{
							mvPlyAdec_ExecuteHandleAudioServer(amng->m_pAdec[i]);
						}
					}
				}
				return;
			}
			CriSjChunk chunk;
			criSj_GetChunk(sj, 1, -1, &chunk);
			if (chunk.m_size >= 0x20)
			{
				CriUsfHeader header;
				criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header);
				int size;
				criUsfCmn_GetContents(chunk.m_data, chunk.m_size, &size);
				const unsigned char type = header.m_type;
				if (type == 1)
				{
					const CriMvPlyAmngHeaderCallback callback = amng->m_headerCallback;
					if (callback != 0 && callback(amng->m_pCallbackPlayer, &chunk, header.m_channelWord) != 1)
					{
						criSj_UngetChunk(sj, 1, &chunk);
						return;
					}
				}
				else if (type == 0)
				{
					bool decode = true;
					if (0 < player->m_startFrame && player->m_audioAtStart != 1)
					{
						if (static_cast<float>(header.m_time) / static_cast<float>(header.m_timeUnit) < player->m_startFrame * 1000.0 / player->m_params.framerate)
						{
							decode = false;
						}
						else
						{
							player->m_audioAtStart = 1;
						}
					}
					if (decode)
					{
						if (criMvPlyAmng_DecodeChunk(amng, &chunk, counts, header.m_channel) == 1)
						{
							return;
						}
						waiting = criSj_GetTotalSize(sj, 1);
						continue;
					}
				}
				criSj_PutChunk(sj, 0, &chunk);
			}
			waiting = criSj_GetTotalSize(sj, 1);
		}
	}

	// every decoder has started and has a block decoded (or the input has ended)
	int criMvPlyAmng_IsReady(CriMvPlyAmngObj* amng, CriMvPlayer* player)
	{
		if (amng == 0)
		{
			return 1;
		}
		for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
		{
			const CriMvPlyAdecObj* const adec = amng->m_pAdec[i];
			if (adec != 0 && player != 0 && adec->m_inUse != 0)
			{
				const int status = criAdec_GetStatus(adec->m_pDecoder);
				if (status == 0 || status == 1 || (static_cast<unsigned int>(criSj_GetTotalSize(adec->m_pOutputSj[0], 1)) < player->m_audioSampleBytes * adec->m_samplesPerBlock && player->m_demuxStopRequested == 0))
				{
					return 0;
				}
			}
		}
		return 1;
	}

	// every decoder has ended and its output is empty
	int criMvPlyAmng_IsEnd(CriMvPlyAmngObj* amng, CriMvPlayer* player)
	{
		if (amng == 0)
		{
			return 1;
		}
		for (int i = 0; i < static_cast<int>(amng->m_numAdec); ++i)
		{
			const CriMvPlyAdecObj* const adec = amng->m_pAdec[i];
			if (adec != 0 && player != 0 && adec->m_inUse != 0 && (criAdec_GetStatus(adec->m_pDecoder) != 3 || static_cast<unsigned int>(criSj_GetTotalSize(adec->m_pOutputSj[0], 1)) > 0))
			{
				return 0;
			}
		}
		return 1;
	}

	int criMvPlyAmng_IsEndTrack(CriMvPlyAmngObj* amng, CriMvPlayer* player, int track)
	{
		if (amng == 0)
		{
			return 1;
		}
		const CriMvPlyAdecObj* const adec = amng->m_pAdec[track];
		if (adec != 0 && player != 0 && adec->m_inUse != 0)
		{
			if (criAdec_GetStatus(adec->m_pDecoder) == 3 && criSj_GetTotalSize(adec->m_pOutputSj[0], 1) == 0)
			{
				return 1;
			}
			return 0;
		}
		return 1;
	}

	unsigned int criMvPlyAmng_GetDataSizeWave(CriMvPlyAmngObj* amng, int track, CriMvPlayer* player, unsigned int channels)
	{
		return criMvPlyAdec_GetDataSizeWave(amng->m_pAdec[track], player, channels);
	}

	// the decoded samples copied out of the channels' output joints into the caller's buffers
	// (16-bit samples), with the count given and the rate
	unsigned int mvPlyAdec_GetWaveInt16(CriMvPlyAdecObj* adec, CriMvPlayer* player, unsigned int channels, void** buffers, CriMvPlyWaveInfo* info, unsigned int asked)
	{
		const unsigned int samples = mvPlyAdec_decideOutputSamples(adec, player, channels, asked);
		if (samples != 0)
		{
			unsigned int left[8];
			unsigned char* target[9];
			for (unsigned int i = 0; i < channels; ++i)
			{
				left[i] = samples;
			}
			for (unsigned int i = 0; i < channels; ++i)
			{
				target[i] = static_cast<unsigned char*>(buffers[i]);
			}
			while (left[0] != 0)
			{
				for (unsigned int i = 0; i < channels; ++i)
				{
					CriSjObject* const sj = adec->m_pOutputSj[i];
					const unsigned int wanted = left[i];
					CriSjChunk chunk;
					criSj_GetChunk(sj, 1, player->m_audioSampleBytes * wanted, &chunk);
					if (chunk.m_size != 0)
					{
						const unsigned int got = chunk.m_size / player->m_audioSampleBytes;
						memcpy(target[i], chunk.m_data, player->m_audioSampleBytes * got);
						target[i] += got * 2;
						left[i] = wanted - got;
					}
					criSj_PutChunk(sj, 0, &chunk);
				}
			}
			info->m_channels = channels;
			info->m_samples = samples;
			info->m_samplingRate = player->m_params.audio_prm[0].m_samplingRate;
		}
		return samples;
	}

	// as mvPlyAdec_GetWaveInt16, float samples
	unsigned int mvPlyAdec_GetWaveFloat(CriMvPlyAdecObj* adec, CriMvPlayer* player, unsigned int channels, void** buffers, CriMvPlyWaveInfo* info, unsigned int asked)
	{
		const unsigned int samples = mvPlyAdec_decideOutputSamples(adec, player, channels, asked);
		if (samples != 0)
		{
			unsigned int left[8];
			unsigned char* target[9];
			for (unsigned int i = 0; i < channels; ++i)
			{
				left[i] = samples;
			}
			for (unsigned int i = 0; i < channels; ++i)
			{
				target[i] = static_cast<unsigned char*>(buffers[i]);
			}
			while (left[0] != 0)
			{
				for (unsigned int i = 0; i < channels; ++i)
				{
					CriSjObject* const sj = adec->m_pOutputSj[i];
					const unsigned int wanted = left[i];
					CriSjChunk chunk;
					criSj_GetChunk(sj, 1, player->m_audioSampleBytes * wanted, &chunk);
					if (chunk.m_size != 0)
					{
						const unsigned int got = chunk.m_size / player->m_audioSampleBytes;
						memcpy(target[i], chunk.m_data, player->m_audioSampleBytes * got);
						target[i] += got * 4;
						left[i] = wanted - got;
					}
					criSj_PutChunk(sj, 0, &chunk);
				}
			}
			info->m_channels = channels;
			info->m_samples = samples;
			info->m_samplingRate = player->m_params.audio_prm[0].m_samplingRate;
		}
		return samples;
	}

	// the audio manager (0x20 bytes) with its input joint (64 chunks per track)
	CriMvPlyAmngObj* criMvPlyAmng_Create(CriMvPlayer* player, _criheap_struct* heap, const CriMvStreamingParameters* params)
	{
		CriMvPlyAmngObj* const amng = static_cast<CriMvPlyAmngObj*>(criHeap_AllocFix(heap, 0x20, "CriMvPly: CriMvPlyAmngObj", 4));
		if (amng == 0)
		{
			crimvply_occurUserError(player, "E07090701M : Can't allocate CriMvPlyAmng handle", 0x20);
			return 0;
		}
		amng->m_pAdec[0] = 0;
		amng->m_pAdec[1] = 0;
		amng->m_numAdec = 0;
		amng->m_unknownC = 0;
		amng->m_pInputSj = 0;
		amng->m_headerCallback = 0;
		amng->m_pCallbackPlayer = 0;
		amng->m_maxChunksAhead = 2;
		int count;
		if (params->num_audio == 0)
		{
			count = 0x40;
		}
		else
		{
			count = static_cast<int>(params->num_audio) << 6;
		}
		CriSjObject* const sj = criSj_CreateUniversal(heap, 0, count);
		amng->m_pInputSj = sj;
		if (sj == 0)
		{
			criMvPlyAmng_Destroy(amng, heap);
			crivmpv_occurUserError(player, "E05063016M : Can't create SJ for input audio.", 0);
			return 0;
		}
		return amng;
	}

	void mvPlyAdec_StopAudioDecoder(const CriMvPlyAdecObj* adec)
	{
		if (adec != 0 && adec->m_pDecoder != 0)
		{
			criAdec_Stop(adec->m_pDecoder);
		}
	}
}  // extern "C"

extern "C"
{
	// the callback the audio manager calls with each audio header, and its player
	void crimvply_amng_SetHeaderCallback(CriMvPlyAmngObj* amng, CriMvPlyAmngHeaderCallback callback, CriMvPlayer* player)
	{
		amng->m_headerCallback = callback;
		amng->m_pCallbackPlayer = player;
	}
}

extern "C"
{
	unsigned int mvPlyAdec_GetWaveInt16(CriMvPlyAdecObj* adec, CriMvPlayer* player, unsigned int channels, void** buffers, CriMvPlyWaveInfo* info, unsigned int samples);
	unsigned int mvPlyAdec_GetWaveFloat(CriMvPlyAdecObj* adec, CriMvPlayer* player, unsigned int channels, void** buffers, CriMvPlyWaveInfo* info, unsigned int samples);
	const CriVdecAlphaInterface* g_crimvply_Alpha;                  // 0x00FF02A4
}

extern "C"
{
	unsigned int criMvPlyAmng_GetWaveInt16(CriMvPlyAmngObj* amng, int track, CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info)
	{
		return mvPlyAdec_GetWaveInt16(amng->m_pAdec[track], player, channels, buffers, info, samples);
	}

	unsigned int criMvPlyAmng_GetWaveFloat(CriMvPlyAmngObj* amng, int track, CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info)
	{
		return mvPlyAdec_GetWaveFloat(amng->m_pAdec[track], player, channels, buffers, info, samples);
	}

	// the alpha decoder's interface (when the library has one)
	void crimvply_InitAlpha()
	{
		g_crimvply_Alpha = criVmpv_GetAlphaInterface();
	}

	void crimvply_AlphaInitialize()
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->Initialize != 0)
		{
			g_crimvply_Alpha->Initialize();
		}
	}

	void crimvply_AlphaFinalize()
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->Finalize != 0)
		{
			g_crimvply_Alpha->Finalize();
		}
	}

	// nothing to detach in this version
	void criAlphaDec_DetachDecModule()
	{
	}

	CriVmpv* crimvply_AlphaCreate(_criheap_struct* heap, int width, int height, int frames, void* buffer, int size, int extra)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->Create != 0)
		{
			return g_crimvply_Alpha->Create(heap, width, height, frames, buffer, size, extra);
		}
		return 0;
	}

	void crimvply_AlphaDestroy(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->Destroy != 0)
		{
			g_crimvply_Alpha->Destroy(alpha);
		}
	}

	CriSjObject* crimvply_AlphaGetInputSj(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->GetInputSj != 0)
		{
			return g_crimvply_Alpha->GetInputSj(alpha);
		}
		return 0;
	}

	int crimvply_AlphaGetStatus(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->GetStatus != 0)
		{
			return g_crimvply_Alpha->GetStatus(alpha);
		}
		return 0;
	}

	void crimvply_AlphaExecute(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->Execute != 0)
		{
			g_crimvply_Alpha->Execute(alpha);
		}
	}

	int crimvply_AlphaDecodeFrame(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->DecodeFrame != 0)
		{
			return g_crimvply_Alpha->DecodeFrame(alpha);
		}
		return 0;
	}

	void crimvply_AlphaStart(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->Start != 0)
		{
			g_crimvply_Alpha->Start(alpha);
		}
	}

	void crimvply_AlphaRequestStop(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->RequestStop != 0)
		{
			g_crimvply_Alpha->RequestStop(alpha);
		}
	}

	void crimvply_AlphaTerminateSupply(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->TerminateSupply != 0)
		{
			g_crimvply_Alpha->TerminateSupply(alpha);
		}
	}

	int crimvply_AlphaGetNumDecPool(CriVmpv* alpha)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->GetNumDecPool != 0)
		{
			return g_crimvply_Alpha->GetNumDecPool(alpha);
		}
		return 0;
	}

	unsigned int crimvply_AlphaGetNextFrameInfo(CriVmpv* alpha, CriMvAlphaFrameInfo* info)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->GetNextFrameInfo != 0)
		{
			return g_crimvply_Alpha->GetNextFrameInfo(alpha, info);
		}
		return 0;
	}

	unsigned int crimvply_AlphaGetFramePointer(CriVmpv* alpha, CriMvAlphaFrameInfo* info)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->GetFramePointer != 0)
		{
			return g_crimvply_Alpha->GetFramePointer(alpha, info);
		}
		return 0;
	}

	void crimvply_AlphaReleaseFramePointer(CriVmpv* alpha, const CriMvAlphaFrameInfo* frame)
	{
		if (g_crimvply_Alpha != 0 && g_crimvply_Alpha->ReleaseFramePointer != 0)
		{
			g_crimvply_Alpha->ReleaseFramePointer(alpha, frame);
		}
	}
}  // extern "C"
