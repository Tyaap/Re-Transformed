#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriMvPlayer.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriUsf/CriUsfHeader.h"
#include <string.h>

// The player handle owns its stream joints (the input and the others), its audio manager, its video decoder, its alpha
// decoder and its state (the stop request). Several of its helpers take the handle as a parameter.

extern "C"
{
	void criUsfDmx_Finalize();   // crivdec.cpp

	void crimvply_ReleaseResources(CriMvPlayer* player);
	int criMvPly_AttachSubAudio(CriMvPlayer* player, _criheap_struct* heap, int track);
	void criMvPly_DetachSubAudio(CriMvPlayer* player);
	void criMvPly_SetSoundOutputBufferSamples(CriMvPlayer* player, unsigned int value);
	void criMvPly_SetAudioTrack(CriMvPlayer* player, unsigned int value);
	int crimvply_IsDecodeIdle(CriMvPlayer* player);
	void crimvply_RequestStop(CriMvPlayer* player);
	void crimvply_SetStopFlags(CriMvPlayer* player);
	void crimvply_FillFrameInfo(CriMvPlayerFrameInfo* info, const CriMvFrameInfo* frame, const CriMvPlayer* player, const CriMvAlphaFrameInfo* alpha,
		unsigned char* image, unsigned int pitch);
	int crimvply_SkipFramesTo(CriMvPlayer* player, CriMvAlphaFrameInfo* alpha, int target);
	void crimvply_DiscardFrames(CriMvPlayer* player);
	unsigned int crimvply_AudioCall0A(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info);
	unsigned int crimvply_AudioCall0B(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info);
	unsigned int crimvply_AudioCall1A(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info);
	unsigned int crimvply_AudioCall1B(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info);
	unsigned int crimvply_AudioSet0(CriMvPlayer* player, unsigned int channels);
	unsigned int crimvply_AudioSet1(CriMvPlayer* player, unsigned int channels);
	int crimvply_AudioReset0(CriMvPlayer* player);
	int crimvply_AudioReset1(CriMvPlayer* player);
	const char* g_criMvPly_Version;  // 0x00C57ED0
	CriMvPlyLibWork g_criMvPly_Work;  // 0x00FF02C0

	void crimvply_UngetMetaChunk(CriMvPlayer* player, CriSjChunk* chunk);
	void crimvply_GetContents(CriMvPlySubtitle* out, const CriSjChunk* data, const CriMvPlayer* player);
	CriSjObject* crimvply_GetInputBuffer(CriMvPlayer* player, unsigned int* size, unsigned int* wanted);
	void crimvply_SetAudioMode(CriMvPlayer* player, int on);
	void crimvply_SetDecodeRange(CriMvPlayer* player, unsigned int from, unsigned int to);
	void crimvply_SetDecodeOption(CriMvPlayer* player, unsigned int option);
	void crimvply_occurUserError(CriMvPlayer* player, const char* message, size_t code);
	void crimvply_transitErrorState(CriMvPlayer* player, const char* message);
	void criMvPly_Initialize();
	void crimvply_ReleaseResourcesInCs(CriMvPlayer* player);
	int criMvPly_GetStatus(const CriMvPlayer* player);
	int crimvply_GetDecodedFrames(CriMvPlayer* player);
	int crimvply_ReleaseSubtitleBuffer(CriMvPlayer* player);
	int checkIfConcatenatable(const CriMvStreamHeader* a, const CriMvStreamHeader* b);

	void resetHandle(CriMvPlayer* player);
	void retrieveHeaderInfo(CriMvPlayer* player, const CriUsfContents* contents, CriMvStreamHeader* info);
	void retrieveAudioHeader(CriMvPlayer* player, const CriUsfContents* contents, CriMvAudioHeader* info);
	void retrieveSubtitleHeader(CriMvPlayer* player, const CriUsfContents* contents, CriMvSubtitleHeader* info);
	void retrieveCuePointHeader(CriMvPlayer* player, const CriUsfContents* contents, CriMvCueHeader* info);
	void criMvPly_CalcSeekPosition(CriMvPlayer* player, const void* data, int len, int frame, unsigned __int64* offset, int* found);

	void retrieveVideoHeader(CriMvPlayer* player, CriMvStreamHeader* record, const CriUsfContents* contents, CriMvVideoHeader* info);
	void retrieveAlphaHeader(CriMvPlayer* player, const CriUsfContents* contents, CriMvAlphaHeader* info);
	void crimvply_ReadNextStreamHeader(CriMvPlayer* player);
	void crimvply_SkipToStartFrame(CriMvPlayer* player);
	void prepareNextHeaderIfCompleted(CriMvStreamRecord* record, CriMvPlayer* player);
	int recordAudioHeaderCb(CriMvPlayer* player, const CriSjChunk* chunk, unsigned char track);
	int recordVideoHeaderCb(CriMvPlayer* player, const CriSjChunk* chunk);
	int recordSubtitleHeader(CriMvPlayer* player, const CriSjChunk* chunk);
	int recordAlphaHeaderCb(CriMvPlayer* player, const CriSjChunk* chunk);
	int decodeUsfHeaderInfo(CriMvPlayer* player);
	unsigned int getSubtitleChunk(CriSjChunk* chunk, unsigned int channel, CriMvPlayer* player);
	void criMvPly_DestroyInCs(CriMvPlayer* player);
	void crimvply_StartInCs(CriMvPlayer* player);
	unsigned int crimvply_AllocateWorkBufferInCs(CriMvPlayer* player, _criheap_struct* heap, const CriMvStreamingParameters* params);
	void copyRemainData(CriMvPlayer* player, CriSjObject* analysis, CriSjObject* input, CriSjObject* target);

	void crimvply_CheckPlayEnd(CriMvPlayer* player);
	void criMvPly_SetDemuxOutputSj(CriMvPlayer* player, CriSjObject* sj, unsigned int stream, unsigned int channel);
	void crimvply_CheckDecodeError(CriMvPlayer* player);
	void crimvply_RequestStopInCs(CriMvPlayer* player);
	void crimvply_UpdateInputStatus(CriMvPlayer* player);
	void crimvply_GetInputChunk(CriMvPlayer* player, CriSjChunk* chunk);
	int crimvply_DecodeHeaderAndKeep(CriMvPlayer* player);
	void crimvply_StartLocked(CriMvPlayer* player);
	unsigned int crimvply_GetSubtitleIfPlaying(CriMvPlayer* player);
	void criMvPly_Destroy(CriMvPlayer* player);
	void crimvply_UpdatePlaying(CriMvPlayer* player);
	unsigned int crimvply_AllocateWorkBufferLocked(CriMvPlayer* player, _criheap_struct* heap, const CriMvStreamingParameters* params);
	void crimvply_IncrementStateLocked(CriMvPlayer* player);
	void crimvply_IncrementStateInCs(CriMvPlayer* player);
	void copyDataFromHeadAnalyToReadBuffer(CriMvPlayer* player);
	int crimvply_AnalyseMetaHeader(CriMvPlayer* player);  // 0x008FBF70 (unnamed)
	int decodeMetaData(CriMvPlayer* player);
	void executeUsfServer(CriMvPlayer* player);
	void executeMvPlyPrepServer(CriMvPlayer* player);

	void criMvPly_PutInputChunk(CriMvPlayer* player, const CriSjChunk* chunk, int used);
	int executeDecHdrStageMetaStart(CriMvPlayer* player);
	void executeMvPlyPlayingServer(CriMvPlayer* player);
	void crimvply_ExecuteInCs(CriMvPlayer* player);

	size_t criMvPly_GetNextFrameInfo(CriMvPlayer* player, CriMvPlayerFrameInfo* info);
	int g_criMvPly_AllowAlphaType2;  // 0x00C57ED4
	void criMvPly_GetStreamingParameters(CriMvPlayer* player, CriMvStreamingParameters* out);
	CriMvPlayer* criMvPly_Create(_criheap_struct* heap);
	int criMvPly_GetFrameARGB8888(CriMvPlayer* player, unsigned char* buffer, unsigned int pitch, unsigned int unused, CriMvPlayerFrameInfo* info);
}

extern "C"
{
	// the player library finalized by its last user: the decoder interface and the USF demultiplexer
	// finalized, the lock destroyed
	void criMvPly_Finalize()
	{
		--g_criMvPly_Work.m_initCount;
		if (g_criMvPly_Work.m_initCount == 0)
		{
			criMvPlyAmng_Finalize();
			criVdec_Finalize();
			criUsfDmx_Finalize();
			if (g_criMvPly_Work.m_cs != 0)
			{
				criCs_Destroy(g_criMvPly_Work.m_cs);
				g_criMvPly_Work.m_cs = 0;
			}
		}
	}
}  // extern "C"

// the streaming parameters (0x280 bytes) of the stream being played (or of the header record before the first): the
// buffer and bit rate, the video, the 32 audio tracks (each with the index size of the audio buffer; the track to play,
// 100 for the first present), the subtitles and the alpha; not playable when alpha type 2 is not allowed
// (g_criMvPly_AllowAlphaType2)
void criMvPly_GetStreamingParameters(CriMvPlayer* player, CriMvStreamingParameters* out)
{
	memset(out, 0, sizeof(CriMvStreamingParameters));
	const int state = player->m_state;
	if (state == CRIMVPLY_STATUS_STOP || state == CRIMVPLY_STATUS_DECHDR || state == CRIMVPLY_STATUS_STOP_PROCESSING || state == CRIMVPLY_STATUS_WAIT_STOP ||
		state == CRIMVPLY_STATUS_ERROR)
	{
		return;
	}
	const CriMvStreamHeader* const record = player->m_recordsRead == 0 ? &player->m_header : &player->m_records[player->m_playingRecord & 1];
	out->buffering_time = player->m_bufferTime;
	out->max_bitrate = record->m_bitRate;
	out->max_chunk_size = record->m_readBufferSize;
	out->min_buffer_size = record->m_minBuffer;
	out->num_video = record->m_videoCount;
	if (record->m_video.m_width > 0)
	{
		out->max_width = record->m_video.m_width;
		out->max_height = record->m_video.m_height;
		out->disp_width = record->m_video.m_dispWidth;
		out->disp_height = record->m_video.m_dispHeight;
		out->num_frame_pool = 0;
		out->framerate = record->m_video.m_frameRate;
		out->total_frames = record->m_video.m_totalFrames;
		out->material_width = record->m_video.m_matWidth;
		out->material_height = record->m_video.m_matHeight;
		out->screen_width = record->m_video.m_screenWidth;
		out->codec_type = record->m_video.m_mpegCodec;
		out->codec_dc_option = record->m_video.m_mpegDcPrecision;
	}
	else
	{
		out->max_width = 0;
		out->max_height = 0;
		out->num_frame_pool = 0;
		out->framerate = 0;
		out->total_frames = 0;
		out->material_width = 0;
		out->material_height = 0;
		out->screen_width = 0;
		out->codec_type = 0;
		out->codec_dc_option = 0;
	}
	out->seekinfo_flag = record->m_video.m_metadataCount != 0 ? 1u : 0u;
	int first = -1;
	for (int track = 0; track < 0x20; ++track)
	{
		const CriMvAudioHeader* const t = &record->m_audio[track];
		CriMvAudioHeader* const o = &out->audio_prm[track];
		if (t->m_channels == 0)
		{
			o->m_samplingRate = 0;
			o->m_channels = 0;
			o->m_totalSamples = 0;
			o->m_indexSize = 0;
		}
		else
		{
			o->m_samplingRate = t->m_samplingRate;
			o->m_channels = t->m_channels;
			o->m_totalSamples = t->m_totalSamples;
			o->m_indexSize = player->m_audioBufferSize;
			if (first == -1)
			{
				first = track;
			}
		}
	}
	const unsigned int tracks = record->m_audioCount;
	out->num_audio = tracks;
	out->track_play_audio = 0xFFFFFFFF;
	if (tracks != 0)
	{
		const int asked = player->m_audioTrack;
		if (asked == 100)
		{
			out->track_play_audio = static_cast<unsigned int>(first);
		}
		else if (-1 < asked && asked < 0x20 && record->m_audio[asked].m_channels != 0)
		{
			out->track_play_audio = static_cast<unsigned int>(asked);
		}
	}
	if (record->m_subtitleCount != 0 && record->m_subtitle.m_valid == 1)
	{
		out->num_subtitle = record->m_subtitle.m_channels;
		out->max_subtitle_size = record->m_subtitle.m_maxSize;
	}
	out->channel_play_subtitle = 0xFFFFFFFF;
	out->is_playable = 1;
	if (out->codec_type == 2 && g_criMvPly_AllowAlphaType2 == 0)
	{
		out->is_playable = 0;
	}
	out->num_alpha = record->m_alphaCount;
	out->alpha_max_width = record->m_alpha.m_width;
	out->alpha_max_height = record->m_alpha.m_height;
	out->alpha_disp_width = record->m_alpha.m_dispWidth;
	out->alpha_disp_height = record->m_alpha.m_dispHeight;
	out->alpha_framerate = record->m_alpha.m_frameRate;
	out->alpha_total_frames = record->m_alpha.m_totalFrames;
	out->alpha_type = record->m_alpha.m_alphaType;
}

void crimvply_ReleaseResources(CriMvPlayer* player)
{
	_criheap_struct* const work = player->m_workHeap;
	if (player->m_subtitleSj != 0)
	{
		criSj_Destroy(player->m_subtitleSj);
		player->m_subtitleSj = 0;
	}
	if (player->m_audioManager != 0)
	{
		criMvPlyAmng_Destroy(player->m_audioManager, work);
		player->m_audioManager = 0;
	}
	if (player->m_alpha != 0)
	{
		crimvply_AlphaDestroy(player->m_alpha);
		player->m_alpha = 0;
		crimvply_AlphaFinalize();
		criAlphaDec_DetachDecModule();
	}
	if (player->m_video != 0)
	{
		criVdec_Destroy(player->m_video);
		player->m_video = 0;
	}
	if (player->m_readSj != 0)
	{
		criSj_Destroy(player->m_readSj);
		player->m_readBufferSize = 0;
		player->m_readBufferExtra = 0;
		player->m_readSj = 0;
	}
	memset(&player->m_params, 0, sizeof(CriMvStreamingParameters));
	player->m_hasWorkBuffer = 0;
}

int criMvPly_AttachSubAudio(CriMvPlayer* player, _criheap_struct* heap, int track)
{
	player->m_audioHeap = heap;
	return criMvPlyAmng_CreateAudioDecoder(player->m_audioManager, player, heap, &player->m_params.audio_prm[track], track, 1) != 0;
}

void criMvPly_DetachSubAudio(CriMvPlayer* player)
{
	criMvPlyAmng_DestroyAudioDecoder(player->m_audioManager, player->m_audioHeap, 1);
	player->m_audioHeap = 0;
}

void criMvPly_SetSoundOutputBufferSamples(CriMvPlayer* player, unsigned int value)
{
	player->m_audioBufferSize = value;
}

void criMvPly_SetAudioTrack(CriMvPlayer* player, unsigned int value)
{
	player->m_audioTrack = value;
}

int crimvply_IsDecodeIdle(CriMvPlayer* player)
{
	if (player->m_video != 0 && criVdec_GetStatus(player->m_video) != 0)
	{
		return 0;
	}
	if (player->m_alpha != 0 && crimvply_AlphaGetStatus(player->m_alpha) != 0)
	{
		return 0;
	}
	return 1;
}

// back to the start: the audio manager and demultiplexer stop, the joints and the audio joints reset and the playback
// state clears
void resetHandle(CriMvPlayer* player)
{
	player->m_concatenating = 0;
	if (player->m_audioManager != 0)
	{
		criMvPlyAmng_Stop(player->m_audioManager);
	}
	if (player->m_demux != 0)
	{
		criUsfDmx_Stop(player->m_demux);
	}
	criSj_Reset(player->m_inputSj);
	if (player->m_readSj != 0)
	{
		criSj_Reset(player->m_readSj);
	}
	if (player->m_analysisSj != 0)
	{
		criSj_Reset(player->m_analysisSj);
	}
	if (player->m_audioManager != 0)
	{
		criMvPlyAmng_ResetAudioSj(player->m_audioManager);
	}
	player->m_heldChunk.m_data = 0;
	player->m_heldChunk.m_size = 0;
	player->m_cridSeen = 0;
	player->m_demuxOutputs = 0;
	player->m_error = 0;
	player->m_startFrame = 0;
	player->m_videoDecodeFrom = 0;
	player->m_alphaDecodeFrom = 0;
	player->m_videoAtStart = 0;
	player->m_alphaAtStart = 0;
	player->m_audioAtStart = 0;
	player->m_metaStage = 0;
	player->m_metaChunks = 0;
	player->m_videoMeta = 0;
	player->m_videoMetaSize = 0;
	player->m_videoMetaRecords = 0;
	player->m_alphaMeta = 0;
	player->m_alphaMetaSize = 0;
	player->m_alphaMetaRecords = 0;
	player->m_cueMeta = 0;
	player->m_cueMetaSize = 0;
}

// two streams can be played back to back when their pictures, formats and audio tracks (count +0x48, two words each of
// 16 bytes from) agree
int checkIfConcatenatable(const CriMvStreamHeader* a, const CriMvStreamHeader* b)
{
	if (a->m_video.m_height != b->m_video.m_height ||
		a->m_video.m_width != b->m_video.m_width ||
		a->m_video.m_frameRate != b->m_video.m_frameRate)
	{
		return 0;
	}
	const unsigned int tracks = a->m_audioCount;
	if (tracks != b->m_audioCount)
	{
		return 0;
	}
	for (unsigned int i = 0; i < tracks; ++i)
	{
		if (a->m_audio[i].m_samplingRate != b->m_audio[i].m_samplingRate)
		{
			return 0;
		}
		if (a->m_audio[i].m_channels != b->m_audio[i].m_channels)
		{
			return 0;
		}
	}
	return 1;
}

// the stream header (a UTF table): the minimum buffer and average bit rate, and per stream its kind: video ('@SFV', at
// most one), audio ('@SFA', at most 32), subtitles ('@SBT'), alpha ('@ALP', at most one; the player notes it) and cue
// points ('@CUE')
void retrieveHeaderInfo(CriMvPlayer* player, const CriUsfContents* contents, CriMvStreamHeader* info)
{
	CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents->m_data, contents->m_size);
	memset(info, 0, sizeof(CriMvStreamHeader));
	info->m_readBufferSize = 0x32000;
	info->m_minBuffer = criUtfRtv_GetDataUint32Fn(utf, 0, "minbuf");
	info->m_bitRate = criUtfRtv_GetDataUint32Fn(utf, 0, "avbps");
	const unsigned int records = static_cast<unsigned int>(criUtfRtv_GetNumRecord(utf));
	for (unsigned int i = 0; i < records; ++i)
	{
		const unsigned int id = criUtfRtv_GetDataUint32Fn(utf, static_cast<int>(i), "stmid");
		switch (id)
		{
		case 0x40534254:
			++info->m_subtitleCount;
			break;
		case 0x40414C50:
			if (++info->m_alphaCount > 1)
			{
				info->m_alphaCount = 1;
			}
			player->m_alphaStreamId = 0x40414C50;
			player->m_alphaChannel = 0;
			break;
		case 0x40435545:
			++info->m_cueCount;
			break;
		case 0x40534641:
			if (++info->m_audioCount > 0x20)
			{
				info->m_audioCount = 0x20;
			}
			break;
		case 0x40534656:
			if (++info->m_videoCount > 1)
			{
				info->m_videoCount = 1;
			}
			break;
		}
	}
	criUtfRtv_Destroy(utf);
}

// the video stream's header: the frame rate, frame count, size, index size (into the chunk stream record), the matte
// and screen sizes, the MPEG codec and DC precision, the metadata and the display size (the matte and display sizes
// default to the picture's)
void retrieveVideoHeader(CriMvPlayer* player, CriMvStreamHeader* record, const CriUsfContents* contents, CriMvVideoHeader* info)
{
	CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents->m_data, contents->m_size);
	const float n = static_cast<float>(criUtfRtv_GetDataUint32Fn(utf, 0, "framerate_n"));
	const float d = static_cast<float>(criUtfRtv_GetDataUint32Fn(utf, 0, "framerate_d"));
	// the frame rate in thousandths of a frame per second
	info->m_frameRate = static_cast<unsigned int>((n * 1000.0) / d);
	info->m_totalFrames = criUtfRtv_GetDataUint32Fn(utf, 0, "total_frames");
	info->m_width = criUtfRtv_GetDataUint32Fn(utf, 0, "width");
	info->m_height = criUtfRtv_GetDataUint32Fn(utf, 0, "height");
	record->m_readBufferSize = criUtfRtv_GetDataUint32Fn(utf, 0, "ixsize");
	info->m_matWidth = criUtfRtv_GetDataUint32Fn(utf, 0, "mat_width");
	if (info->m_matWidth == 0)
	{
		info->m_matWidth = info->m_width;
	}
	info->m_matHeight = criUtfRtv_GetDataUint32Fn(utf, 0, "mat_height");
	if (info->m_matHeight == 0)
	{
		info->m_matHeight = info->m_height;
	}
	info->m_screenWidth = criUtfRtv_GetDataUint32Fn(utf, 0, "scrn_width");
	info->m_mpegCodec = criUtfRtv_GetDataUint32Fn(utf, 0, "mpeg_codec");
	info->m_mpegDcPrecision = criUtfRtv_GetDataUint32Fn(utf, 0, "mpeg_dcprec");
	info->m_metadataCount = criUtfRtv_GetDataUint32Fn(utf, 0, "metadata_count");
	info->m_metadataSize = criUtfRtv_GetDataUint32Fn(utf, 0, "metadata_size");
	info->m_dispWidth = criUtfRtv_GetDataUint32Fn(utf, 0, "disp_width");
	if (info->m_dispWidth == 0)
	{
		info->m_dispWidth = info->m_width;
	}
	info->m_dispHeight = criUtfRtv_GetDataUint32Fn(utf, 0, "disp_height");
	if (info->m_dispHeight == 0)
	{
		info->m_dispHeight = info->m_height;
	}
	criUtfRtv_Destroy(utf);
}

void retrieveAudioHeader(CriMvPlayer* player, const CriUsfContents* contents, CriMvAudioHeader* info)
{
	CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents->m_data, contents->m_size);
	info->m_samplingRate = criUtfRtv_GetDataUint32Fn(utf, 0, "sampling_rate");
	info->m_channels = criUtfRtv_GetDataUint32Fn(utf, 0, "num_channels");
	info->m_totalSamples = criUtfRtv_GetDataUint32Fn(utf, 0, "total_samples");
	info->m_indexSize = criUtfRtv_GetDataUint32Fn(utf, 0, "ixsize");
	criUtfRtv_Destroy(utf);
}

void retrieveSubtitleHeader(CriMvPlayer* player, const CriUsfContents* contents, CriMvSubtitleHeader* info)
{
	CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents->m_data, contents->m_size);
	info->m_channels = criUtfRtv_GetDataUint32Fn(utf, 0, "num_channels");
	const unsigned int unit = criUtfRtv_GetDataUint32Fn(utf, 0, "time_unit");
	info->m_timeUnit = unit;
	info->m_timeUnitHigh = 0;
	info->m_maxSize = 0x400;
	if (info->m_channels != 0 && (info->m_timeUnitHigh != 0 || unit != 0))
	{
		info->m_valid = 1;
	}
	criUtfRtv_Destroy(utf);
}

void retrieveCuePointHeader(CriMvPlayer* player, const CriUsfContents* contents, CriMvCueHeader* info)
{
	CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents->m_data, contents->m_size);
	info->m_metadataCount = criUtfRtv_GetDataUint32Fn(utf, 0, "metadata_count");
	info->m_metadataSize = criUtfRtv_GetDataUint32Fn(utf, 0, "metadata_size");
	info->m_totalPoints = criUtfRtv_GetDataUint32Fn(utf, 0, "total_points");
	const unsigned int unit = criUtfRtv_GetDataUint32Fn(utf, 0, "time_unit");
	info->m_timeUnit = unit;
	info->m_timeUnitHigh = 0;
	if (info->m_metadataCount == 1 && info->m_metadataSize != 0 && info->m_totalPoints != 0 && (info->m_timeUnitHigh != 0 || unit != 0))
	{
		info->m_valid = 1;
	}
	criUtfRtv_Destroy(utf);
}

void retrieveAlphaHeader(CriMvPlayer* player, const CriUsfContents* contents, CriMvAlphaHeader* info)
{
	CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents->m_data, contents->m_size);
	const float n = static_cast<float>(criUtfRtv_GetDataUint32Fn(utf, 0, "framerate_n"));
	const float d = static_cast<float>(criUtfRtv_GetDataUint32Fn(utf, 0, "framerate_d"));
	// the frame rate in thousandths of a frame per second
	info->m_frameRate = static_cast<unsigned int>((n * 1000.0) / d);
	info->m_totalFrames = criUtfRtv_GetDataUint32Fn(utf, 0, "total_frames");
	info->m_width = criUtfRtv_GetDataUint32Fn(utf, 0, "width");
	info->m_height = criUtfRtv_GetDataUint32Fn(utf, 0, "height");
	info->m_alphaType = criUtfRtv_GetDataUint32Fn(utf, 0, "alpha_type");
	info->m_metadataCount = criUtfRtv_GetDataUint32Fn(utf, 0, "metadata_count");
	info->m_metadataSize = criUtfRtv_GetDataUint32Fn(utf, 0, "metadata_size");
	info->m_dispWidth = criUtfRtv_GetDataUint32Fn(utf, 0, "disp_width");
	if (info->m_dispWidth == 0)
	{
		info->m_dispWidth = info->m_width;
	}
	info->m_dispHeight = criUtfRtv_GetDataUint32Fn(utf, 0, "disp_height");
	if (info->m_dispHeight == 0)
	{
		info->m_dispHeight = info->m_height;
	}
	criUtfRtv_Destroy(utf);
}

// the metadata on the analysis joint: the end (type 2) finishes once some metadata was seen (counts it); each metadata
// chunk (type 3) is kept: the video's (its record count), the alpha's and the cue points' (the count) filled into the
// event table (0x28 bytes each: the name, the time, the time unit, the type and the parameter);
// anything else ends the metadata
int decodeMetaData(CriMvPlayer* player)
{
	CriSjObject* const sj = player->m_analysisSj;
	int result = 0;
	int done = 0;
	int waiting = criSj_GetTotalSize(sj, 1);
	for (;;)
	{
		if (waiting == 0)
		{
			return result;
		}
		CriSjChunk chunk;
		criSj_GetChunk(sj, 1, -1, &chunk);
		if (chunk.m_size < 0x20)
		{
			criSj_UngetChunk(sj, 1, &chunk);
		}
		else
		{
			CriUsfHeader header;
			criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header);
			int size;
			const unsigned char* const contents = criUsfCmn_GetContents(chunk.m_data, chunk.m_size, &size);
			const unsigned char type = header.m_type;
			if (type == 2)
			{
				if (player->m_metaChunks != 0)
				{
					done = 1;
				}
				criSj_PutChunk(sj, 2, &chunk);
				result = done;
			}
			else if (type != 3)
			{
				criSj_UngetChunk(sj, 1, &chunk);
				return 1;
			}
			else
			{
				++player->m_metaChunks;
				result = done;
				const unsigned int id = header.m_id;
				if (id == 0x40414C50)
				{
					player->m_alphaMeta = contents;
					player->m_alphaMetaSize = size;
					CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents, size);
					player->m_alphaMetaRecords = criUtfRtv_GetNumRecord(utf);
					criUtfRtv_Destroy(utf);
					criSj_PutChunk(sj, 2, &chunk);
				}
				else if (id == 0x40435545)
				{
					player->m_cueMetaSize = size;
					player->m_cueMeta = contents;
					CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents, size);
					const unsigned int points = static_cast<unsigned int>(criUtfRtv_GetNumRecord(utf));
					player->m_cuePointInfo.m_count = points;
					// (with fewer points than the header declares the original looped here for ever; those there are used)
					const int nameField = criUtfRtv_ConvFieldNameToNo(utf, "name");
					const int parameterField = criUtfRtv_ConvFieldNameToNo(utf, "parameter");
					const int timeField = criUtfRtv_ConvFieldNameToNo(utf, "time");
					for (unsigned int i = 0; i < player->m_cuePointInfo.m_count; ++i)
					{
						CriUtfValue value;
						CriMvCuePoint* const event = &player->m_cuePointInfo.m_points[i];
						criUtfRtv_GetData(utf, i, nameField, &value);
						event->m_nameSize = value.m_byteCount;
						event->m_name = value.m_byteCount == 0 ? 0 : value.m_bytes;
						event->m_time = criUtfRtv_GetDataUint64(utf, static_cast<int>(i), timeField);
						event->m_timeUnit = player->m_header.m_cue.m_timeUnit;
						event->m_timeUnitHigh = player->m_header.m_cue.m_timeUnitHigh;
						event->m_type = criUtfRtv_GetDataUint32Fn(utf, static_cast<int>(i), "cue_type");
						criUtfRtv_GetData(utf, i, parameterField, &value);
						event->m_parameterSize = value.m_byteCount;
						event->m_parameter = value.m_byteCount == 0 ? 0 : value.m_bytes;
						event->m_fired = 0;
					}
					criUtfRtv_Destroy(utf);
					criSj_PutChunk(sj, 2, &chunk);
				}
				else if (id == 0x40534656)
				{
					player->m_videoMeta = contents;
					player->m_videoMetaSize = size;
					CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, contents, size);
					player->m_videoMetaRecords = criUtfRtv_GetNumRecord(utf);
					criUtfRtv_Destroy(utf);
					criSj_PutChunk(sj, 2, &chunk);
				}
				else
				{
					criSj_PutChunk(sj, 2, &chunk);
					result = done;
				}
			}
		}
		if (result == 1)
		{
			return 1;
		}
		waiting = criSj_GetTotalSize(sj, 1);
	}
}

// the seek table: the offset of the last entry at or before the frame and that entry's frame
void criMvPly_CalcSeekPosition(CriMvPlayer* player, const void* data, int len, int frame, unsigned __int64* offset, int* found)
{
	int last = 0;
	unsigned __int64 position = 0;
	CriUtfRtv* const utf = criUtfRtv_Create(player->m_localHeap, data, len);
	const int records = criUtfRtv_GetNumRecord(utf);
	for (int record = 0; record < records; ++record)
	{
		if (frame < static_cast<int>(criUtfRtv_GetDataUint32Fn(utf, record, "ofs_frmid")))
		{
			break;
		}
		last = record;
		position = criUtfRtv_GetDataUint64(utf, record, 0);
	}
	*offset = position;
	*found = static_cast<int>(criUtfRtv_GetDataUint32Fn(utf, last, "ofs_frmid"));
	criUtfRtv_Destroy(utf);
}

// a stop request: a stopped or finished player (STOP, PLAYEND) is set to STOP; one already waiting to stop
// (WAIT_PLAYEND, WAIT_STOP) is left alone; any other is marked STOP_PROCESSING and its decoders are asked to stop
void crimvply_RequestStop(CriMvPlayer* player)
{
	const int state = player->m_state;
	if (state == CRIMVPLY_STATUS_STOP || state == CRIMVPLY_STATUS_PLAYEND)
	{
		player->m_state = CRIMVPLY_STATUS_STOP;
		return;
	}
	if (state == CRIMVPLY_STATUS_WAIT_STOP || state == CRIMVPLY_STATUS_WAIT_PLAYEND)
	{
		return;
	}
	player->m_stopRequested = 1;
	player->m_state = CRIMVPLY_STATUS_STOP_PROCESSING;
	if (player->m_video != 0)
	{
		criVdec_RequestStop(player->m_video);
	}
	if (player->m_alpha != 0)
	{
		crimvply_AlphaRequestStop(player->m_alpha);
	}
}

void crimvply_SetStopFlags(CriMvPlayer* player)
{
	player->m_demuxStopRequested = 1;
	player->m_busy = 1;
	criUsfDmx_SetInputEnd(player->m_demux);
}

// the frame information handed out: the frame's number, sizes, frame rate and time, its
// concatenated movie and colour-space flag, the display size and whether the alpha frame has one
void crimvply_FillFrameInfo(CriMvPlayerFrameInfo* info, const CriMvFrameInfo* frame, const CriMvPlayer* player, const CriMvAlphaFrameInfo* alpha,
	unsigned char* image, unsigned int pitch)
{
	info->m_image = image;
	info->m_frameId = frame->m_frameId;
	info->m_concatIndex = static_cast<unsigned int>(frame->m_concatIndex);
	info->m_width = frame->m_width;
	info->m_height = frame->m_height;
	info->m_pitch = pitch;
	info->m_frameRate = frame->m_pitch;
	info->m_time = frame->m_time;
	info->m_timeUnit = frame->m_timeUnit;
	info->m_cscFlag = static_cast<unsigned int>(frame->m_cscFlag);
	info->m_dispWidth = player->m_params.disp_width;
	info->m_dispHeight = player->m_params.disp_height;
	if (alpha != 0)
	{
		info->m_alphaValue = alpha->m_hasAlpha;
	}
}

// the alpha decoder catches up with the video frame: its frames before the target are dropped;
// the alpha frame then holds the next one
int crimvply_SkipFramesTo(CriMvPlayer* player, CriMvAlphaFrameInfo* alpha, int target)
{
	if (player->m_alpha == 0 || crimvply_AlphaGetNextFrameInfo(player->m_alpha, alpha) == 0)
	{
		return 0;
	}
	if (alpha->m_frameId < target)
	{
		for (;;)
		{
			if (crimvply_AlphaGetFramePointer(player->m_alpha, alpha) != 0)
			{
				crimvply_AlphaReleaseFramePointer(player->m_alpha, 0);
			}
			const int frameId = alpha->m_frameId;
			if (frameId + 1 == target || target <= frameId)
			{
				break;
			}
		}
	}
	return 1;
}

void crimvply_DiscardFrames(CriMvPlayer* player)
{
	CriMvAlphaFrameInfo frame;
	while (crimvply_AlphaGetFramePointer(player->m_alpha, &frame) != 0)
	{
		crimvply_AlphaReleaseFramePointer(player->m_alpha, 0);
	}
}

unsigned int crimvply_AudioCall0A(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info)
{
	return criMvPlyAmng_GetWaveInt16(player->m_audioManager, 0, player, channels, buffers, samples, info);
}

unsigned int crimvply_AudioCall0B(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info)
{
	return criMvPlyAmng_GetWaveFloat(player->m_audioManager, 0, player, channels, buffers, samples, info);
}

unsigned int crimvply_AudioCall1A(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info)
{
	return criMvPlyAmng_GetWaveInt16(player->m_audioManager, 1, player, channels, buffers, samples, info);
}

unsigned int crimvply_AudioCall1B(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info)
{
	return criMvPlyAmng_GetWaveFloat(player->m_audioManager, 1, player, channels, buffers, samples, info);
}

unsigned int crimvply_AudioSet0(CriMvPlayer* player, unsigned int channels)
{
	return criMvPlyAmng_GetDataSizeWave(player->m_audioManager, 0, player, channels);
}

unsigned int crimvply_AudioSet1(CriMvPlayer* player, unsigned int channels)
{
	return criMvPlyAmng_GetDataSizeWave(player->m_audioManager, 1, player, channels);
}

int crimvply_AudioReset0(CriMvPlayer* player)
{
	return criMvPlyAmng_IsEndTrack(player->m_audioManager, player, 0);
}

int crimvply_AudioReset1(CriMvPlayer* player)
{
	return criMvPlyAmng_IsEndTrack(player->m_audioManager, player, 1);
}

// while playing, the header of the next concatenated stream (the other of the two stream records) is read from the
// analysis joint once ('CRID'): its audio, video, subtitle and alpha counts are noted and the record is ready
void crimvply_ReadNextStreamHeader(CriMvPlayer* player)
{
	if (player == 0)
	{
		return;
	}
	CriSjObject* const sj = player->m_analysisSj;
	const int state = player->m_state;
	if (sj == 0 || state == CRIMVPLY_STATUS_STOP || state == CRIMVPLY_STATUS_DECHDR || state == CRIMVPLY_STATUS_WAIT_PREP)
	{
		return;
	}
	const unsigned int slot = player->m_readingRecord;
	if ((player->m_playingRecord & 1) == slot || player->m_records[slot].m_reading == 1)
	{
		return;
	}
	if (criSj_GetTotalSize(sj, 1) == 0)
	{
		return;
	}
	CriSjChunk chunk;
	criSj_GetChunk(sj, 1, -1, &chunk);
	if (chunk.m_size >= 0x20)
	{
		CriUsfHeader header;
		CriUsfContents contents = { 0, 0 };
		criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header);
		contents.m_data = criUsfCmn_GetContents(chunk.m_data, chunk.m_size, &contents.m_size);
		if (header.m_id == 0x43524944)
		{
			const unsigned int at = player->m_readingRecord;
			CriMvStreamRecord* const info = &player->m_records[at];
			retrieveHeaderInfo(player, &contents, info);
			info->m_audioLeft = static_cast<int>(info->m_audioCount);
			info->m_videoLeft = static_cast<int>(info->m_videoCount);
			info->m_subtitleLeft = static_cast<int>(info->m_subtitleCount);
			info->m_alphaLeft = static_cast<int>(info->m_alphaCount);
			info->m_cueLeft = 0;
			info->m_reading = 1;
		}
	}
	criSj_PutChunk(sj, 0, &chunk);
}

// a start frame: the video's decoded frames before it are dropped (then), and the alpha's (then)
void crimvply_SkipToStartFrame(CriMvPlayer* player)
{
	if (player->m_startFrame <= 0)
	{
		return;
	}
	CriMvFrameInfo frame;
	if (player->m_videoAtStart == 1)
	{
		if (player->m_alpha == 0 || player->m_alphaAtStart == 1)
		{
			return;
		}
	}
	else
	{
		while (criVdec_GetNextFrameInfo(player->m_video, &frame) != 0)
		{
			if (player->m_startFrame <= frame.m_frameId)
			{
				player->m_videoAtStart = 1;
				break;
			}
			criVdec_GetFramePointer(player->m_video, &frame);
			criVdec_ReleaseFramePointer(player->m_video, &frame);
		}
	}
	if (player->m_alpha == 0 || player->m_alphaAtStart == 1 || criVdec_GetNextFrameInfo(player->m_alpha, &frame) == 0)
	{
		return;
	}
	while (frame.m_frameId < player->m_startFrame)
	{
		criVdec_GetFramePointer(player->m_alpha, &frame);
		criVdec_ReleaseFramePointer(player->m_alpha, &frame);
		if (criVdec_GetNextFrameInfo(player->m_alpha, &frame) == 0)
		{
			return;
		}
	}
	player->m_alphaAtStart = 1;
}

void crimvply_UngetMetaChunk(CriMvPlayer* player, CriSjChunk* chunk)
{
	if (player != 0 && player->m_subtitleSj != 0)
	{
		criSj_UngetChunk(player->m_subtitleSj, 1, chunk);
	}
}

// a USF chunk's contents: the payload, its 64-bit position and sizes, the player's frame number and its time from the
// video decoder's rate
void crimvply_GetContents(CriMvPlySubtitle* out, const CriSjChunk* data, const CriMvPlayer* player)
{
	int size;
	const CriUsfSubtitle* const contents = reinterpret_cast<const CriUsfSubtitle*>(criUsfCmn_GetContents(data->m_data, data->m_size, &size));
	out->m_channel = contents->m_channel;
	out->m_timeUnit = contents->m_timeUnit;
	out->m_time = contents->m_time;
	out->m_duration = contents->m_duration;
	out->m_text = contents->m_text;
	out->m_size = contents->m_size;
	const unsigned int frame = static_cast<unsigned int>(player->m_frameNumber);
	out->m_frame = frame;
	unsigned __int64 time;
	unsigned __int64 rate;
	criVdec_GetOffsetConcatenated(player->m_video, frame, &time, &rate);
	out->m_start = (time / rate) * static_cast<unsigned __int64>(out->m_timeUnit) + static_cast<unsigned __int64>(out->m_time);
}

// the buffer the input is read into (none while concatenating): the input joint, or the metadata joint, while reading
// headers (state 1), else the read joint; and how much to read (an eighth of the bit rate scaled by the read ratio, at
// most what is free)
CriSjObject* crimvply_GetInputBuffer(CriMvPlayer* player, unsigned int* size, unsigned int* wanted)
{
	unsigned int free = 0;
	CriSjObject* buffer = 0;
	unsigned int want = 0;
	if (player->m_concatenating == 0)
	{
		if (player->m_state == CRIMVPLY_STATUS_DECHDR)
		{
			if (player->m_metaStage == 0)
			{
				buffer = player->m_inputSj;
				free = player->m_inputSjSize;
			}
			else
			{
				buffer = player->m_metaSj;
				free = static_cast<unsigned int>(player->m_metaSjSize);
			}
			want = free;
		}
		else
		{
			buffer = player->m_readSj;
			free = player->m_readBufferSize;
			want = static_cast<unsigned int>(static_cast<float>(player->m_params.max_bitrate >> 3) * player->m_readRatio);
			if (free < want)
			{
				want = free;
			}
		}
	}
	if (size != 0)
	{
		*size = free;
	}
	if (wanted != 0)
	{
		*wanted = want;
	}
	return buffer;
}

void crimvply_SetAudioMode(CriMvPlayer* player, int on)
{
	player->m_audioMode = on;
	player->m_audioSampleBytes = on != 0 ? 4u : 2u;
}

void crimvply_SetDecodeRange(CriMvPlayer* player, unsigned int from, unsigned int to)
{
	player->m_startFrame = from;
	player->m_videoDecodeFrom = to;
}

void crimvply_SetDecodeOption(CriMvPlayer* player, unsigned int option)
{
	player->m_alphaDecodeFrom = option;
}

void crimvply_occurUserError(CriMvPlayer* player, const char* message, size_t code)
{
	if (player != 0)
	{
		player->m_error = 1;
	}
	criErr_NotifyAll(0, message, code, 0, player);
}

// the player (when one) in the error state; the message is only reported by debug libraries
void crimvply_transitErrorState(CriMvPlayer* player, const char*)
{
	if (player != 0)
	{
		player->m_error = 1;
	}
}

// the library's first initialisation clears its work, sets up the modules and makes its lock
void criMvPly_Initialize()
{
	g_criMvPly_Version = "\ncriMvPly/PCx86 Ver.2.00 Build:Mar 20 2009 19:33:00\n\0Append: MSC1400\n";
	if (g_criMvPly_Work.m_initCount == 0)
	{
		memset(&g_criMvPly_Work, 0, sizeof(g_criMvPly_Work));
		criUsfDmx_Initialize();
		criCft_InitAlpha();
		criVdec_Initialize();
		criMvPlyAmng_Initialize();
		CFT_Init();
		g_criMvPly_Work.m_cs = criCs_Create(g_criMvPly_Work.m_csWork, 0x48);
		if (g_criMvPly_Work.m_cs == 0)
		{
			criErr_NotifyAll(0, "E07020200M : Can't create critical section handle for library work.", 0, 0, 0);
		}
	}
	++g_criMvPly_Work.m_initCount;
}

void crimvply_ReleaseResourcesInCs(CriMvPlayer* player)
{
	criCs_Enter(player->m_cs);
	crimvply_ReleaseResources(player);
	criCs_Leave(player->m_cs);
}

int criMvPly_GetStatus(const CriMvPlayer* player)
{
	return player->m_state;
}

int crimvply_GetDecodedFrames(CriMvPlayer* player)
{
	criCs_Enter(g_criMvPly_Work.m_cs);
	if (player == 0)
	{
		criCs_Leave(g_criMvPly_Work.m_cs);
		return 0;
	}
	const int frames = criVdec_DecodeFrame(player->m_video);
	if (player->m_alpha != 0)
	{
		crimvply_AlphaDecodeFrame(player->m_alpha);
	}
	criCs_Leave(g_criMvPly_Work.m_cs);
	return frames;
}

int crimvply_ReleaseSubtitleBuffer(CriMvPlayer* player)
{
	criCs_Enter(player->m_cs);
	if (player->m_metaSj != 0)
	{
		criSj_Destroy(player->m_metaSj);
		player->m_metaSj = 0;
	}
	if (player->m_cuePointInfo.m_points != 0)
	{
		criHeap_Free(player->m_heap, player->m_cuePointInfo.m_points);
		player->m_cuePointInfo.m_points = 0;
	}
	criCs_Leave(player->m_cs);
	return 1;
}

// a stream record whose headers have all arrived (none of its audio, video, subtitle, alpha or cue counts left) must
// match the playing stream to follow it (a user error otherwise); the next record becomes the one being read
void prepareNextHeaderIfCompleted(CriMvStreamRecord* record, CriMvPlayer* player)
{
	if (record->m_audioLeft != 0 || record->m_videoLeft != 0 || record->m_subtitleLeft != 0 ||
		record->m_alphaLeft != 0 || record->m_cueLeft != 0)
	{
		return;
	}
	if (checkIfConcatenatable(&player->m_header, record) == 0)
	{
		crimvply_occurUserError(player, "E07092101M: Entried movie file can not be concatenated with playing file.", 0);
	}
	record->m_reading = 0;
	++player->m_recordsRead;
	player->m_readingRecord = static_cast<unsigned short>((player->m_readingRecord + 1) % 2);
}

// the demultiplexer's header callbacks: while a record is being read, a header chunk of at least 32 bytes is
// retrieved into the record and its count drops
int recordAudioHeaderCb(CriMvPlayer* player, const CriSjChunk* chunk, unsigned char track)
{
	CriMvStreamRecord* const record = &player->m_records[player->m_readingRecord];
	if (record->m_reading == 0)
	{
		return 0;
	}
	if (chunk->m_size >= 0x20)
	{
		CriUsfContents contents;
		contents.m_data = criUsfCmn_GetContents(chunk->m_data, chunk->m_size, &contents.m_size);
		retrieveAudioHeader(player, &contents, &record->m_audio[track]);
		--record->m_audioLeft;
		prepareNextHeaderIfCompleted(record, player);
	}
	return 1;
}

int recordVideoHeaderCb(CriMvPlayer* player, const CriSjChunk* chunk)
{
	CriMvStreamRecord* const record = &player->m_records[player->m_readingRecord];
	if (record->m_reading == 0)
	{
		return 0;
	}
	if (chunk->m_size >= 0x20)
	{
		CriUsfContents contents;
		contents.m_data = criUsfCmn_GetContents(chunk->m_data, chunk->m_size, &contents.m_size);
		retrieveVideoHeader(player, record, &contents, &record->m_video);
		--record->m_videoLeft;
		prepareNextHeaderIfCompleted(record, player);
	}
	return 1;
}

int recordSubtitleHeader(CriMvPlayer* player, const CriSjChunk* chunk)
{
	CriMvStreamRecord* const record = &player->m_records[player->m_readingRecord];
	if (record->m_reading == 0)
	{
		return 0;
	}
	if (chunk->m_size >= 0x20)
	{
		CriUsfContents contents;
		contents.m_data = criUsfCmn_GetContents(chunk->m_data, chunk->m_size, &contents.m_size);
		retrieveSubtitleHeader(player, &contents, &record->m_subtitle);
		--record->m_subtitleLeft;
		prepareNextHeaderIfCompleted(record, player);
	}
	return 1;
}

int recordAlphaHeaderCb(CriMvPlayer* player, const CriSjChunk* chunk)
{
	CriMvStreamRecord* const record = &player->m_records[player->m_readingRecord];
	if (record->m_reading == 0)
	{
		return 0;
	}
	if (chunk->m_size >= 0x20)
	{
		CriUsfContents contents;
		contents.m_data = criUsfCmn_GetContents(chunk->m_data, chunk->m_size, &contents.m_size);
		retrieveAlphaHeader(player, &contents, &record->m_alpha);
		--record->m_alphaLeft;
		prepareNextHeaderIfCompleted(record, player);
	}
	return 1;
}

// the headers on the analysis joint: the first must be a 'CRID' stream header (else the input is not USF and the player is in error),
// each header chunk (type 1) of a stream is retrieved into the header record (video, the first of each kind for alpha
// and audio below 32, subtitles and cue points), the end of headers (type 2) finishes; the chunks counted go to lane 2
int decodeUsfHeaderInfo(CriMvPlayer* player)
{
	CriSjObject* const sj = player->m_analysisSj;
	int done = 0;
	int result = 0;
	if (criSj_GetTotalSize(sj, 1) == 0)
	{
		return 0;
	}
	for (;;)
	{
		CriSjChunk chunk;
		criSj_GetChunk(sj, 1, -1, &chunk);
		if (chunk.m_size < 0x20)
		{
			criSj_UngetChunk(sj, 1, &chunk);
		}
		else
		{
			CriUsfHeader header;
			CriUsfContents contents;
			criUsfCmn_ParseUsfHeaderStd(chunk.m_data, chunk.m_size, &header);
			contents.m_data = criUsfCmn_GetContents(chunk.m_data, chunk.m_size, &contents.m_size);
			const unsigned int id = header.m_id;
			const unsigned char type = header.m_type;
			const unsigned char channel = header.m_channel;
			if (player->m_headerChunks == 0)
			{
				if (id != 0x43524944)
				{
					player->m_error = 1;
					criErr_NotifyAll(0, "E05063020M : Input file is not USF file.", id, 0, player);
					criSj_UngetChunk(sj, 1, &chunk);
					return result;
				}
				player->m_header.m_valid = 1;
				retrieveHeaderInfo(player, &contents, &player->m_header);
			}
			else if (id == 0x43524944)
			{
				retrieveHeaderInfo(player, &contents, &player->m_header);
			}
			else if (type == 1)
			{
				if (id < 0x40534255)
				{
					if (id == 0x40534254)
					{
						retrieveSubtitleHeader(player, &contents, &player->m_header.m_subtitle);
					}
					else if (id == 0x40414C50)
					{
						if (channel == 0)
						{
							retrieveAlphaHeader(player, &contents, &player->m_header.m_alpha);
						}
					}
					else if (id == 0x40435545)
					{
						retrieveCuePointHeader(player, &contents, &player->m_header.m_cue);
					}
				}
				else if (id == 0x40534641)
				{
					if (channel < 0x20)
					{
						retrieveAudioHeader(player, &contents, &player->m_header.m_audio[channel]);
					}
				}
				else if (id == 0x40534656 && channel == 0)
				{
					retrieveVideoHeader(player, &player->m_header, &contents, &player->m_header.m_video);
				}
			}
			else if (type == 2)
			{
				done = 1;
			}
			criSj_PutChunk(sj, 2, &chunk);
			++player->m_headerChunks;
			result = done;
		}
		if (result == 1)
		{
			return 1;
		}
		if (criSj_GetTotalSize(sj, 1) == 0)
		{
			return result;
		}
	}
}

// what the header analysis read is replayed: the analysed chunks (lane 2) are dropped, the data
// still waiting on the analysis joint and then on the input are copied into the target joint
void copyRemainData(CriMvPlayer* player, CriSjObject* analysis, CriSjObject* input, CriSjObject* target)
{
	if (player->m_concatenating != 0)
	{
		return;
	}
	CriSjChunk chunk;
	while (criSj_GetTotalSize(analysis, 2) != 0)
	{
		criSj_GetChunk(analysis, 2, -1, &chunk);
	}
	CriSjChunk free;
	while (criSj_GetTotalSize(analysis, 1) != 0)
	{
		criSj_GetInputChunk(target, &free);
		criSj_GetChunk(analysis, 1, -1, &chunk);
		if (free.m_size < chunk.m_size)
		{
			criErr_NotifyAll(0, "E08120301M : Illigal data size of analize header against demux data line.", free.m_size, 0, player);
		}
		memcpy(free.m_data, chunk.m_data, chunk.m_size);
		criSj_PutInputChunk(target, &free, chunk.m_size);
	}
	while (criSj_GetTotalSize(input, 1) != 0)
	{
		criSj_GetInputChunk(target, &free);
		criSj_GetChunk(input, 1, -1, &chunk);
		if (free.m_size < chunk.m_size)
		{
			criErr_NotifyAll(0, "E08120302M : Illigal data size in read buffer data line of analize header.", free.m_size, 0, player);
		}
		memcpy(free.m_data, chunk.m_data, chunk.m_size);
		criSj_PutInputChunk(target, &free, chunk.m_size);
		criSj_PutChunk(input, 0, &chunk);
	}
}

// the end of play: once the video (and alpha, its frames dropped) decoders have finished (3)
// and the audio manager is done with no input chunk held, the player resets to state 6
void crimvply_CheckPlayEnd(CriMvPlayer* player)
{
	if (player->m_video != 0)
	{
		if (criVdec_GetStatus(player->m_video) != 3)
		{
			return;
		}
		if (player->m_alpha != 0)
		{
			crimvply_DiscardFrames(player);
			if (crimvply_AlphaGetStatus(player->m_alpha) != 3)
			{
				return;
			}
		}
	}
	if (criMvPlyAmng_IsEnd(player->m_audioManager, player) == 1 && player->m_heldChunk.m_size == 0)
	{
		resetHandle(player);
		player->m_state = CRIMVPLY_STATUS_WAIT_PLAYEND;
	}
}

void criMvPly_SetDemuxOutputSj(CriMvPlayer* player, CriSjObject* sj, unsigned int stream, unsigned int channel)
{
	CriUsfDmx* const dmx = player->m_demux;
	const unsigned int index = player->m_demuxOutputs;
	if (player->m_demuxOutputLimit <= index)
	{
		criErr_NotifyAll(0, "E05063025M : Can't entry output sj to demux more than limit.", index, 0, player);
	}
	criUsfDmx_SetOutputSj(dmx, index, sj, stream, channel);
	++player->m_demuxOutputs;
}

// a decoder that failed (4) puts the player in its error state
void crimvply_CheckDecodeError(CriMvPlayer* player)
{
	CriVmpv* decoder = player->m_video;
	if (decoder != 0)
	{
		criVdec_Execute(decoder);
		if (criVdec_GetStatus(decoder) == 4)
		{
			player->m_error = 1;
			return;
		}
	}
	decoder = player->m_alpha;
	if (decoder == 0)
	{
		return;
	}
	crimvply_AlphaExecute(decoder);
	if (crimvply_AlphaGetStatus(decoder) == 4)
	{
		player->m_error = 1;
	}
}

// the demultiplexer's step: an error stops the player; reading the headers it first checks that the input starts 'CRID'
// (once seen); at the end of its input the decoders are told
void executeUsfServer(CriMvPlayer* player)
{
	CriUsfDmx* const dmx = player->m_demux;
	if (criUsfDmx_GetStatus(dmx) == 4)
	{
		player->m_error = 1;
		return;
	}
	if (player->m_state == CRIMVPLY_STATUS_WAIT_PREP)
	{
		return;
	}
	if (player->m_cridSeen == 0 && player->m_state == CRIMVPLY_STATUS_DECHDR && player->m_headerChunks == 0)
	{
		CriSjChunk chunk;
		criSj_GetChunk(player->m_inputSj, 1, -1, &chunk);
		const unsigned char* const data = chunk.m_data;
		if (data == 0 || chunk.m_size < 4)
		{
			criSj_UngetChunk(player->m_inputSj, 1, &chunk);
			return;
		}
		if (data[0] != 'C' || data[1] != 'R' || data[2] != 'I' || data[3] != 'D')
		{
			criSj_UngetChunk(player->m_inputSj, 1, &chunk);
			crimvply_occurUserError(player, "E07020701M: Input is not CRI Movie data.", 0);
			return;
		}
		criSj_UngetChunk(player->m_inputSj, 1, &chunk);
		player->m_cridSeen = 1;
	}
	if (player->m_cridSeen == 1)
	{
		criUsfDmx_Execute(dmx);
	}
	if (criUsfDmx_GetStatus(dmx) == 2)
	{
		criMvPlyAmng_Pause(player->m_audioManager);
		if (player->m_video != 0)
		{
			criVdec_TerminateSupply(player->m_video);
			if (player->m_alpha != 0)
			{
				crimvply_AlphaTerminateSupply(player->m_alpha);
			}
		}
	}
}

// start: only from stop or the end of play; the header demultiplexer starts on the input (its output) and the stream
// records are cleared (state 1, reading the first)
void crimvply_StartInCs(CriMvPlayer* player)
{
	const int state = player->m_state;
	CriUsfDmx* const dmx = player->m_demux;
	if (state != CRIMVPLY_STATUS_STOP && state != CRIMVPLY_STATUS_PLAYEND)
	{
		player->m_error = 1;
		criErr_NotifyAll(0, "E05121602M : Can't execute start function when CriMvPly handle status is not STOP/PLAYEND.", static_cast<unsigned int>(state), 0, player);
		return;
	}
	player->m_demuxStopRequested = 0;
	player->m_headerChunks = 0;
	memset(&player->m_header, 0, sizeof(CriMvStreamHeader));
	player->m_concatenating = 0;
	criUsfDmx_SetInputSj(dmx, player->m_inputSj);
	criUsfDmx_SetOutputSj(dmx, 0, player->m_analysisSj, 0, 0xFFFFFFFF);
	criUsfDmx_SetThrououtSwitch(dmx, 0);
	criUsfDmx_Start(dmx);
	memset(&player->m_records[0], 0, sizeof(player->m_records));
	player->m_records[0].m_reading = 0;
	player->m_records[1].m_reading = 0;
	player->m_recordsRead = 0;
	player->m_playingRecord = 0;
	player->m_inputBufferSize = 0;
	player->m_inputFree = 0;
	player->m_inputWanted = 0;
	player->m_busy = 0;
	player->m_readingRecord = 1;
	player->m_state = CRIMVPLY_STATUS_DECHDR;
}

void crimvply_RequestStopInCs(CriMvPlayer* player)
{
	criCs_Enter(player->m_cs);
	crimvply_RequestStop(player);
	criCs_Leave(player->m_cs);
}

// the input's state: the buffer size, its free part and how much to read
void crimvply_UpdateInputStatus(CriMvPlayer* player)
{
	player->m_inputBufferSize = 0;
	player->m_inputFree = 0;
	player->m_inputWanted = 0;
	if (player->m_state == CRIMVPLY_STATUS_STOP)
	{
		return;
	}
	unsigned int size;
	unsigned int wanted;
	CriSjObject* const sj = crimvply_GetInputBuffer(player, &size, &wanted);
	if (sj != 0)
	{
		const int used = criSj_GetTotalSize(sj, 0);
		player->m_inputBufferSize = size;
		player->m_inputFree = size - used;
		player->m_inputWanted = wanted;
	}
}

// the free input space to fill (held until put back), unless stopped, ended or in error
void crimvply_GetInputChunk(CriMvPlayer* player, CriSjChunk* chunk)
{
	chunk->m_data = 0;
	chunk->m_size = 0;
	if (player->m_concatenating == 1 || player->m_busy == 1)
	{
		return;
	}
	switch (player->m_state)
	{
	case CRIMVPLY_STATUS_STOP:
	case CRIMVPLY_STATUS_WAIT_PREP:
	case CRIMVPLY_STATUS_WAIT_PLAYEND:
	case CRIMVPLY_STATUS_PLAYEND:
	case CRIMVPLY_STATUS_STOP_PROCESSING:
	case CRIMVPLY_STATUS_WAIT_STOP:
	case CRIMVPLY_STATUS_ERROR:
		return;
	}
	CriSjObject* const sj = crimvply_GetInputBuffer(player, 0, 0);
	if (sj == 0 || player->m_heldChunk.m_size != 0)
	{
		return;
	}
	criSj_GetChunk(sj, 0, -1, &player->m_heldChunk);
	if (player->m_heldChunk.m_size == 0)
	{
		chunk->m_data = 0;
		chunk->m_size = 0;
		return;
	}
	chunk->m_data = player->m_heldChunk.m_data;
	chunk->m_size = player->m_heldChunk.m_size;
}

// the input filled by the caller: the chunk taken by criMvPly_GetInputChunk is split at the used length, the rest given
// back and the used part passed on
void criMvPly_PutInputChunk(CriMvPlayer* player, const CriSjChunk* chunk, int used)
{
	if (player->m_concatenating == 1 || chunk->m_data == 0 || chunk->m_size == 0)
	{
		return;
	}
	switch (player->m_state)
	{
	case CRIMVPLY_STATUS_STOP:
	case CRIMVPLY_STATUS_WAIT_PREP:
	case CRIMVPLY_STATUS_STOP_PROCESSING:
		player->m_heldChunk.m_data = 0;
		player->m_heldChunk.m_size = 0;
		return;
	}
	CriSjObject* const sj = crimvply_GetInputBuffer(player, 0, 0);
	if (sj == 0)
	{
		crimvply_occurUserError(player, "E05063026M : Can't exec criMvPly_PutInputChunk() before AllocateWorkBuffer.", 0);
		return;
	}
	if (chunk->m_size == 0)
	{
		return;
	}
	CriSjChunk* const held = &player->m_heldChunk;
	if (held->m_data == chunk->m_data && held->m_size == chunk->m_size)
	{
		CriSjChunk rest;
		criSj_SplitChunk(held, used, held, &rest);
		criSj_UngetChunk(sj, 0, &rest);
		criSj_PutChunk(sj, 1, held);
		held->m_data = 0;
		held->m_size = 0;
		return;
	}
	crimvply_occurUserError(player, "E05063027M : Chunk is not same to one by criMvPly_GetInputChunk().", reinterpret_cast<size_t>(chunk->m_data));
}

// the next frame converted into the caller's buffer (32-bit colour; the alpha plane, when the
// stream has one, into its alpha), with its information; the frames are released afterwards
int criMvPly_GetFrameARGB8888(CriMvPlayer* player, unsigned char* buffer, unsigned int pitch, unsigned int, CriMvPlayerFrameInfo* info)
{
	info->m_image = 0;
	info->m_frameId = 0xFFFFFFFF;
	info->m_concatIndex = 0;
	info->m_width = 0;
	info->m_height = 0;
	info->m_dispWidth = 0;
	info->m_dispHeight = 0;
	info->m_frameRate = 0;
	info->m_time = 0;
	info->m_timeUnit = 1;
	info->m_cscFlag = 0;
	info->m_alphaValue = 0;
	if (player->m_stopRequested == 1 || (player->m_state != CRIMVPLY_STATUS_PLAYING && player->m_state != CRIMVPLY_STATUS_WAIT_PLAYING))
	{
		return 0;
	}
	CriMvFrameInfo frame;
	if (criVdec_GetFramePointer(player->m_video, &frame) == 0)
	{
		return 0;
	}
	CriMvAlphaFrameInfo alpha;
	const CriMvAlphaFrameInfo* alphaInfo = 0;
	if (player->m_alpha != 0)
	{
		if (crimvply_AlphaGetFramePointer(player->m_alpha, &alpha) == 0)
		{
			criErr_NotifyAll(0, "E08082502M : Cannot get the pointer to alpha frame buffer.", 0, 0, 0);
			return 0;
		}
		alphaInfo = &alpha;
	}
	else
	{
		memset(&alpha, 0, sizeof(alpha));
	}
	// the picture's three planes, then the alpha frame's image as the fourth
	CriMvPlyYuvBuffers source;
	source.m_numPlanes = 3;
	for (int i = 0; i < 3; ++i)
	{
		source.m_planes[i] = frame.m_planes[i];
	}
	source.m_planes[3].m_address = alpha.m_imageAddress;
	source.m_planes[3].m_width = alpha.m_width;
	source.m_planes[3].m_height = alpha.m_height;
	source.m_planes[3].m_pitch = alpha.m_pitch;
	CriMvPlyImageBuffer target;
	target.m_numPlanes = 1;
	target.m_plane.m_data = buffer;
	target.m_plane.m_width = frame.m_width;
	target.m_plane.m_height = frame.m_height;
	target.m_plane.m_pitch = pitch;
	const CriCftTable* colourTable = 0;
	criCft_ConvertYcc420ToArgb8888(&source, &target, &colourTable);
	if (source.m_planes[3].m_address != 0)
	{
		// the alpha image takes the luma plane's place (its pitch stays the luma's)
		source.m_planes[0].m_address = source.m_planes[3].m_address;
		source.m_planes[0].m_width = source.m_planes[3].m_width;
		source.m_planes[0].m_height = source.m_planes[3].m_height;
		const unsigned char* alphaTable = 0;
		criCft_ConvertAlpha(&source, &target, &alphaTable);
	}
	crimvply_FillFrameInfo(info, &frame, player, alphaInfo, buffer, pitch);
	player->m_playingRecord = frame.m_concatIndex;
	if (player->m_alpha != 0)
	{
		crimvply_AlphaReleaseFramePointer(player->m_alpha, &alpha);
	}
	criVdec_ReleaseFramePointer(player->m_video, &frame);
	return 1;
}

// the next decoded frame while playing (states 4 / 5, no stop requested) with its information;
// an alpha stream that has ended before the video is an error
size_t criMvPly_GetNextFrameInfo(CriMvPlayer* player, CriMvPlayerFrameInfo* info)
{
	info->m_image = 0;
	info->m_frameId = 0xFFFFFFFF;
	info->m_concatIndex = 0;
	info->m_width = 0;
	info->m_height = 0;
	info->m_dispWidth = 0;
	info->m_dispHeight = 0;
	info->m_frameRate = 0;
	info->m_time = 0;
	info->m_timeUnit = 1;
	info->m_cscFlag = 0;
	info->m_alphaValue = 0;
	if (player->m_stopRequested == 1 || (player->m_state != CRIMVPLY_STATUS_PLAYING && player->m_state != CRIMVPLY_STATUS_WAIT_PLAYING))
	{
		return 0;
	}
	CriMvFrameInfo frame;
	const size_t image = criVdec_GetNextFrameInfo(player->m_video, &frame);
	if (image == 0)
	{
		return 0;
	}
	if (player->m_alpha != 0 && crimvply_AlphaGetStatus(player->m_alpha) == 3)
	{
		crimvply_occurUserError(player, "E08092600M : Alpha channel is longer than video frame. should be same.", 0);
		return 0;
	}
	CriMvAlphaFrameInfo alpha;
	const CriMvAlphaFrameInfo* alphaInfo = 0;
	if (player->m_alpha != 0)
	{
		if (crimvply_SkipFramesTo(player, &alpha, frame.m_frameId) == 0)
		{
			return 0;
		}
		alphaInfo = &alpha;
	}
	crimvply_FillFrameInfo(info, &frame, player, alphaInfo, reinterpret_cast<unsigned char*>(image), 0);
	return image;
}

// the subtitle joint: headers are recorded (counting the frames), other chunks passed over until one of the channel
// asked for is found (left in place); the count of chunks passed is returned
unsigned int getSubtitleChunk(CriSjChunk* chunk, unsigned int channel, CriMvPlayer* player)
{
	chunk->m_data = 0;
	unsigned int passed = 0;
	chunk->m_size = 0;
	if (player == 0 || player->m_subtitleSj == 0)
	{
		return 0;
	}
	CriSjObject* const sj = player->m_subtitleSj;
	CriSjChunk current;
	criSj_GetChunk(sj, 1, -1, &current);
	for (;;)
	{
		if (current.m_data == 0 || current.m_size < 0x20)
		{
			return passed;
		}
		CriUsfHeader header;
		criUsfCmn_ParseUsfHeaderStd(current.m_data, current.m_size, &header);
		if (header.m_type == 1)
		{
			if (recordSubtitleHeader(player, &current) == 0)
			{
				criSj_UngetChunk(sj, 1, &current);
				return 0;
			}
			++player->m_frameNumber;
			criSj_PutChunk(sj, 0, &current);
		}
		else if (header.m_type == 2)
		{
			criSj_PutChunk(sj, 0, &current);
		}
		else
		{
			CriMvPlySubtitle contents;
			crimvply_GetContents(&contents, &current, player);
			if (channel == contents.m_channel)
			{
				*chunk = current;
				return passed;
			}
			criSj_PutChunk(sj, 0, &current);
		}
		++passed;
		criSj_GetChunk(sj, 1, -1, &current);
	}
}

// destroy: from stop or the end of play only; everything the player made is released and its memory (then itself) given
// back to its heap
void criMvPly_DestroyInCs(CriMvPlayer* player)
{
	if (player == 0)
	{
		return;
	}
	const int state = player->m_state;
	player->m_valid = 0;
	if (state != CRIMVPLY_STATUS_STOP && state != CRIMVPLY_STATUS_PLAYEND)
	{
		player->m_error = 1;
		criErr_NotifyAll(0, "E05063009M : Don't call criMvPly_Destroy() at illigal status", static_cast<unsigned int>(state), 0, player);
	}
	criCs_Enter(player->m_cs);
	crimvply_ReleaseResources(player);
	criCs_Leave(player->m_cs);
	crimvply_ReleaseSubtitleBuffer(player);
	if (player->m_analysisSj != 0)
	{
		criSj_Destroy(player->m_analysisSj);
		player->m_analysisSj = 0;
	}
	if (player->m_demux != 0)
	{
		criUsfDmx_Destroy(player->m_demux);
		player->m_demux = 0;
	}
	if (player->m_inputSj != 0)
	{
		criSj_Destroy(player->m_inputSj);
		player->m_inputSj = 0;
	}
	if (player->m_localHeap != 0)
	{
		criHeap_Destroy(player->m_localHeap);
		player->m_localHeap = 0;
	}
	_criheap_struct* const heap = player->m_heap;
	if (player->m_localHeapBuffer != 0)
	{
		criHeap_Free(heap, player->m_localHeapBuffer);
		player->m_localHeapBuffer = 0;
	}
	CRITICAL_SECTION* const cs = player->m_cs;
	if (cs != 0)
	{
		player->m_cs = 0;
		criCs_Destroy(cs);
	}
	void* const work = player->m_csWork;
	if (work != 0)
	{
		player->m_csWork = 0;
		criHeap_Free(heap, work);
	}
	criHeap_Free(heap, player);
}

// the work buffers for the streaming parameters (0x280 bytes, kept) from the heap given: the read buffer (an eighth of
// the bit rate times the buffering time, at least the minimum, rounded up to 2 KB, with 0x2800 of slack; none when
// concatenating), the video decoder (with its alpha decoder), the audio manager (and the audio track's decoder) and the
// subtitle joint; a player not stopped or prepared is an error
unsigned int crimvply_AllocateWorkBufferInCs(CriMvPlayer* player, _criheap_struct* heap, const CriMvStreamingParameters* params)
{
	const int state = player->m_state;
	if (state != CRIMVPLY_STATUS_STOP && state != CRIMVPLY_STATUS_WAIT_PREP)
	{
		player->m_error = 1;
		criErr_NotifyAll(0, "E05063010M : Don't call criMvPly_AllocateWorkBuffer() at illigal status.", static_cast<unsigned int>(state), 0, player);
		return 0;
	}
	if (player->m_hasWorkBuffer == 1)
	{
		criCs_Enter(player->m_cs);
		crimvply_ReleaseResources(player);
		criCs_Leave(player->m_cs);
	}
	memcpy(&player->m_params, params, sizeof(CriMvStreamingParameters));
	player->m_workHeap = heap;
	unsigned int size;
	unsigned int extra;
	if (player->m_concatenating == 0)
	{
		unsigned int read = static_cast<unsigned int>(static_cast<float>(params->max_bitrate >> 3) * params->buffering_time);
		if (read < params->min_buffer_size)
		{
			read = params->min_buffer_size;
		}
		size = (read + 0x800) / 0x800 * 0x800;
		extra = 0x2800;
		player->m_readBufferSize = size;
		player->m_readBufferExtra = extra;
		CriSjObject* const sj = criSj_CreateRingBuffer(heap, static_cast<int>(size), static_cast<int>(extra), 0x40, "CriMvPly: ReadBuf");
		player->m_readSj = sj;
		if (sj == 0)
		{
			player->m_error = 1;
			criErr_NotifyAll(0, "E05063012M : Can't create SJ for read buffer.", 0, 0, player);
			criCs_Enter(player->m_cs);
			crimvply_ReleaseResources(player);
			criCs_Leave(player->m_cs);
			return 0;
		}
	}
	else
	{
		size = 0;
		extra = 0;
		player->m_readBufferSize = 0;
		player->m_readBufferExtra = 0;
		player->m_readSj = 0;
	}
	if (player->m_concatenating == 0)
	{
		player->m_decoderExtraSize = extra;
		player->m_decoderBufferSize = size;
		CriSjChunk chunk;
		criSj_GetChunk(player->m_readSj, 0, -1, &chunk);
		player->m_decoderBuffer = chunk.m_data;
		criSj_UngetChunk(player->m_readSj, 0, &chunk);
	}
	if (params->num_video != 0)
	{
		player->m_videoStreamId = 0x40534656;
		player->m_videoChannel = 0;
		const bool own = player->m_concatenating == 0;
		CriVmpv* const video = criVdec_Create(heap, params->max_width, params->max_height, params->num_frame_pool, own ? player->m_decoderBuffer : 0,
			own ? player->m_decoderBufferSize : 0, own ? player->m_decoderExtraSize : 0);
		player->m_video = video;
		if (video == 0)
		{
			player->m_error = 1;
			criErr_NotifyAll(0, "E05063013M : Can't create Video decoder.", 0, 0, player);
			criCs_Enter(player->m_cs);
			crimvply_ReleaseResources(player);
			criCs_Leave(player->m_cs);
			return 0;
		}
		crivmpv_SetDecodeThreads(video, player->m_decodeThreadMask);
		criVdec_SetFramerate(player->m_video, params->framerate);
		if (params->num_alpha == 0)
		{
			player->m_alpha = 0;
		}
		else
		{
			if (params->alpha_type == 1)
			{
				crimvply_InitAlpha();
			}
			crimvply_AlphaInitialize();
			CriVmpv* const alpha = crimvply_AlphaCreate(heap, params->max_width, params->max_height, params->num_frame_pool, player->m_decoderBuffer,
				player->m_decoderBufferSize, player->m_decoderExtraSize);
			player->m_alpha = alpha;
			if (alpha == 0)
			{
				crimvply_occurUserError(player, "E08082100M : Can't create Alpha decoder.", 0);
				crimvply_ReleaseResourcesInCs(player);
				return 0;
			}
		}
	}
	CriMvPlyAmngObj* const amng = criMvPlyAmng_Create(player, heap, params);
	player->m_audioManager = amng;
	if (amng == 0)
	{
		criErr_NotifyAll(0, "E07090703M : Can't create CriMvPlyAmng handle", 0, 0, player);
		criCs_Enter(player->m_cs);
		crimvply_ReleaseResources(player);
		criCs_Leave(player->m_cs);
		return 0;
	}
	const int track = static_cast<int>(params->track_play_audio);
	if (-1 < track && criMvPlyAmng_CreateAudioDecoder(amng, player, heap, &params->audio_prm[track], track, 0) == 0)
	{
		crimvply_ReleaseResourcesInCs(player);
		return 0;
	}
	CriSjObject* const subtitles = criSj_CreateUniversal(heap, 0, 0x40);
	player->m_subtitleSj = subtitles;
	if (subtitles == 0)
	{
		crimvply_occurUserError(player, "E06102501M : Can't create Sj for subtitle data.", 0);
		crimvply_ReleaseResourcesInCs(player);
		return 0;
	}
	player->m_subtitleChannel = params->channel_play_subtitle;
	player->m_hasWorkBuffer = 1;
	return 1;
}

// a decoded header (when the player is not in error) is kept as the playing stream's record
int crimvply_DecodeHeaderAndKeep(CriMvPlayer* player)
{
	const int decoded = decodeUsfHeaderInfo(player);
	if (player->m_error == 1 || decoded != 1)
	{
		return 0;
	}
	static_cast<CriMvStreamHeader&>(player->m_records[0]) = player->m_header;
	return 1;
}

// the metadata's buffer: room for the metadata (plus 0x800, the alpha's metadata and the cue points' metadata, at least
// what is waiting) as a joint and, with cue points, their event table (0x28 bytes per point)
int crimvply_AnalyseMetaHeader(CriMvPlayer* player)
{
	if (player->m_metaSj != 0)
	{
		crimvply_ReleaseSubtitleBuffer(player);
	}
	int size = static_cast<int>(player->m_header.m_video.m_metadataSize) + 0x800;
	player->m_metaSjSize = size;
	if (player->m_header.m_alphaCount != 0)
	{
		player->m_metaSjSize = static_cast<int>(player->m_header.m_alpha.m_metadataSize) + size;
	}
	if (player->m_header.m_cueCount != 0)
	{
		player->m_metaSjSize = player->m_metaSjSize + static_cast<int>(player->m_header.m_cue.m_metadataSize);
	}
	const int waiting = criSj_GetTotalSize(player->m_analysisSj, 1) + criSj_GetTotalSize(player->m_inputSj, 1);
	if (player->m_metaSjSize < waiting)
	{
		player->m_metaSjSize = waiting;
	}
	CriSjObject* const sj = criSj_CreateRingBuffer(player->m_heap, player->m_metaSjSize, 0, 0x40, "CriMvPly: MetaInput");
	player->m_metaSj = sj;
	if (sj == 0)
	{
		player->m_error = 1;
		criErr_NotifyAll(0, "E08120201M : Can't create meta SJ.", 0, 0, player);
		return 0;
	}
	if (player->m_header.m_cueCount == 0)
	{
		player->m_cuePointInfo.m_points = 0;
		return 1;
	}
	CriMvCuePoint* const table = static_cast<CriMvCuePoint*>(criHeap_AllocFix(player->m_heap,
		static_cast<int>(player->m_header.m_cue.m_totalPoints) * sizeof(CriMvCuePoint), "CriMvPly: EventTable", 4));
	player->m_cuePointInfo.m_points = table;
	if (table == 0)
	{
		criSj_Destroy(player->m_metaSj);
		player->m_metaSj = 0;
		player->m_error = 1;
		criErr_NotifyAll(0, "E09011601M : Can't allocate EventTable Memory.", 0, 0, player);
		return 0;
	}
	memset(table, 0, player->m_header.m_cue.m_totalPoints * sizeof(CriMvCuePoint));
	return 1;
}

// preparing to play (with a work buffer): the demultiplexer is set up once on the read buffer (or the concatenated one)
// with outputs for headers, video, alpha and subtitles and the header callbacks; the decoders get their decode ranges;
// play starts (state 4) once the decoders have buffered enough (frames) past the start frame and the audio is ready
void executeMvPlyPrepServer(CriMvPlayer* player)
{
	CriUsfDmx* const dmx = player->m_demux;
	if (player->m_hasWorkBuffer != 1)
	{
		return;
	}
	CriSjObject* const input = player->m_concatenating == 0 ? player->m_readSj : player->m_concatenatedSj;
	if (criUsfDmx_GetStatus(dmx) == 0)
	{
		criUsfDmx_SetInputSj(dmx, input);
		criSj_Reset(player->m_analysisSj);
		criMvPly_SetDemuxOutputSj(player, player->m_analysisSj, 0x43524944, 0xFFFFFFFF);
		crimvply_amng_SetHeaderCallback(player->m_audioManager, recordAudioHeaderCb, player);
		crivmpv_SetPictureCallback(player->m_video, recordVideoHeaderCb, player);
		if (player->m_video != 0)
		{
			CriSjObject* const videoInput = criVdec_GetInputSj(player->m_video);
			if (videoInput == 0)
			{
				criErr_NotifyAll(0, "E05063022M : Can't get input SJ of Video decoder.", 0, 0, player);
			}
			criMvPly_SetDemuxOutputSj(player, videoInput, player->m_videoStreamId, player->m_videoChannel);
			criVdec_Start(player->m_video);
			crivmpv_SetFrameOffset(player->m_video, player->m_videoDecodeFrom, player->m_startFrame - player->m_videoDecodeFrom);
			player->m_frameNumber = 0;
			if (player->m_alpha != 0)
			{
				if (player->m_header.m_alpha.m_alphaType == 1)
				{
					crivmpv_SetPictureCallback(player->m_alpha, recordAlphaHeaderCb, player);
				}
				CriSjObject* const alphaInput = crimvply_AlphaGetInputSj(player->m_alpha);
				if (alphaInput == 0)
				{
					crivmpv_occurUserError(player, "E08082103M : Can't get input SJ of Alpha decoder.", 0);
				}
				criMvPly_SetDemuxOutputSj(player, alphaInput, player->m_alphaStreamId, player->m_alphaChannel);
				crimvply_AlphaStart(player->m_alpha);
				crivmpv_SetFrameOffset(player->m_alpha, player->m_alphaDecodeFrom, player->m_startFrame - player->m_alphaDecodeFrom);
			}
		}
		if (player->m_audioManager != 0)
		{
			mvPlyAdec_StartAudioDecoder(player->m_audioManager, player);
		}
		if (player->m_subtitleSj != 0)
		{
			criMvPly_SetDemuxOutputSj(player, player->m_subtitleSj, 0x40534254, 0);
		}
		criUsfDmx_SetThrououtSwitch(dmx, 1);
		criUsfDmx_Start(dmx);
		if (player->m_demuxStopRequested == 1)
		{
			criUsfDmx_SetInputEnd(dmx);
		}
	}
	if (player->m_video != 0)
	{
		const int video = criVdec_GetStatus(player->m_video);
		if (video == 1 || video == 0)
		{
			return;
		}
		if (static_cast<unsigned int>(criVdec_GetNumDecPool(player->m_video)) < player->m_params.num_frame_pool && 0 < criVdec_GetNumPictureData(player->m_video))
		{
			return;
		}
		if (0 < player->m_startFrame && player->m_videoAtStart != 1)
		{
			return;
		}
		if (player->m_alpha != 0)
		{
			const int alpha = crimvply_AlphaGetStatus(player->m_alpha);
			if (alpha == 1 || alpha == 0)
			{
				return;
			}
			if (static_cast<unsigned int>(crimvply_AlphaGetNumDecPool(player->m_alpha)) < player->m_params.num_frame_pool)
			{
				return;
			}
		}
	}
	if (criMvPlyAmng_IsReady(player->m_audioManager, player) == 1)
	{
		player->m_state = CRIMVPLY_STATUS_WAIT_PLAYING;
	}
}

void copyDataFromHeadAnalyToReadBuffer(CriMvPlayer* player)
{
	if (player->m_videoDecodeFrom <= 0)
	{
		copyRemainData(player, player->m_analysisSj, player->m_header.m_video.m_metadataCount != 0 ? player->m_metaSj : player->m_inputSj, player->m_readSj);
	}
}

void crimvply_StartLocked(CriMvPlayer* player)
{
	criCs_Enter(player->m_cs);
	crimvply_StartInCs(player);
	criCs_Leave(player->m_cs);
}

unsigned int crimvply_GetSubtitleIfPlaying(CriMvPlayer* player)
{
	CriSjChunk chunk = { 0, 0 };
	if (player == 0 || player->m_subtitleSj == 0)
	{
		return 0;
	}
	const int state = player->m_state;
	if (state == CRIMVPLY_STATUS_STOP || state == CRIMVPLY_STATUS_DECHDR || state == CRIMVPLY_STATUS_WAIT_PREP || state == CRIMVPLY_STATUS_PREP ||
		state == CRIMVPLY_STATUS_WAIT_PLAYING)
	{
		return 0;
	}
	const unsigned int result = getSubtitleChunk(&chunk, player->m_subtitleChannel, player);
	crimvply_UngetMetaChunk(player, &chunk);
	return result;
}

void criMvPly_Destroy(CriMvPlayer* player)
{
	criCs_Enter(g_criMvPly_Work.m_cs);
	criMvPly_DestroyInCs(player);
	criCs_Leave(g_criMvPly_Work.m_cs);
}

void crimvply_UpdatePlaying(CriMvPlayer* player)
{
	const int state = player->m_state;
	if (state == CRIMVPLY_STATUS_STOP || state == CRIMVPLY_STATUS_WAIT_STOP || state == CRIMVPLY_STATUS_PLAYEND || state == CRIMVPLY_STATUS_WAIT_PLAYEND)
	{
		return;
	}
	crimvply_GetSubtitleIfPlaying(player);
	crimvply_ReadNextStreamHeader(player);
	crimvply_SkipToStartFrame(player);
	crimvply_UpdateInputStatus(player);
}

unsigned int crimvply_AllocateWorkBufferLocked(CriMvPlayer* player, _criheap_struct* heap, const CriMvStreamingParameters* params)
{
	criCs_Enter(player->m_cs);
	const unsigned int result = crimvply_AllocateWorkBufferInCs(player, heap, params);
	criCs_Leave(player->m_cs);
	return result;
}

// the player steps on: header analysis done (WAIT_PREP: with a work buffer the analysed data is copied, the
// demultiplexer stops and preparing starts; else an error), ready (WAIT_PLAYING to PLAYING), the end (WAIT_PLAYEND
// to PLAYEND) or a stop (WAIT_STOP to STOP; the frame number is reset)
void crimvply_IncrementStateInCs(CriMvPlayer* player)
{
	switch (player->m_state)
	{
	case CRIMVPLY_STATUS_WAIT_PREP:
		if (player->m_hasWorkBuffer == 1)
		{
			copyDataFromHeadAnalyToReadBuffer(player);
			criUsfDmx_Stop(player->m_demux);
			player->m_busy = 0;
			player->m_state = CRIMVPLY_STATUS_PREP;
			return;
		}
		crimvply_occurUserError(player, "E05063019M : Can't start movie without work buffer.", 0);
		return;
	case CRIMVPLY_STATUS_WAIT_PLAYING:
		player->m_state = CRIMVPLY_STATUS_PLAYING;
		return;
	case CRIMVPLY_STATUS_WAIT_PLAYEND:
		player->m_state = CRIMVPLY_STATUS_PLAYEND;
		player->m_frameNumber = -1;
		return;
	case CRIMVPLY_STATUS_WAIT_STOP:
		player->m_state = CRIMVPLY_STATUS_STOP;
		player->m_frameNumber = -1;
		return;
	}
}

// (its blocks and what they hold are mostly pointers)
static const unsigned int kLocalHeapSize = 0x2800 / 4 * sizeof(void*);

// a player handle (0xC00 bytes from the heap given): its lock, a local heap (kLocalHeapSize), the
// header analysis joint, the demultiplexer (8 outputs) and the header output joint, then its
// defaults (buffering time 1.0, an audio buffer of 0x4000, audio track 100: the first, read ratio 0.8)
CriMvPlayer* criMvPly_Create(_criheap_struct* heap)
{
	if (g_criMvPly_Work.m_initCount < 1)
	{
		criErr_NotifyAll(0, "E09031803M : criMvPly_Create was called without Initialization.", 0, 0, 0);
		return 0;
	}
	if (heap == 0)
	{
		return 0;
	}
	CriMvPlayer* const player = static_cast<CriMvPlayer*>(criHeap_AllocFix(heap, sizeof(CriMvPlayer), "CriMvPly: HnObj", 4));
	if (player == 0)
	{
		criErr_NotifyAll(0, "E05063001M : Can't allocate handle object memory.", 0xC00, 0, 0);
		return 0;
	}
	memset(player, 0, sizeof(CriMvPlayer));
	player->m_state = CRIMVPLY_STATUS_STOP;
	player->m_heap = heap;
	void* const csWork = criHeap_AllocFix(heap, 0x48, "CriMvPly: CriCsWork", 4);
	player->m_csWork = csWork;
	if (csWork == 0)
	{
		criMvPly_Destroy(player);
		criErr_NotifyAll(0, "E08102001M : Can't allocate cs handle memory.", 0x48, 0, 0);
		return 0;
	}
	CRITICAL_SECTION* const cs = criCs_Create(csWork, 0x48);
	player->m_cs = cs;
	if (cs == 0)
	{
		criMvPly_Destroy(player);
		criErr_NotifyAll(0, "E05081501M : Can't create CriticalSection for CRI Movie.", 0, 0, 0);
		return 0;
	}
	player->m_localHeapSize = kLocalHeapSize;
	void* const local = criHeap_AllocFix(heap, kLocalHeapSize, "CriMvPly: LocalHeapBuf", 4);
	player->m_localHeapBuffer = local;
	if (local == 0)
	{
		criMvPly_Destroy(player);
		criErr_NotifyAll(0, "E05063002M : Can't allocate internal heap memory.", kLocalHeapSize, 0, 0);
		return 0;
	}
	player->m_inputSjSize = 0x2800;
	_criheap_struct* const localHeap = criHeap_Create(local, player->m_localHeapSize);
	player->m_localHeap = localHeap;
	if (localHeap == 0)
	{
		criMvPly_Destroy(player);
		criErr_NotifyAll(0, "E05063005M : Can't create internal heap handle.", 0, 0, 0);
		return 0;
	}
	CriSjObject* const analysis = criSj_CreateRingBuffer(heap, static_cast<int>(player->m_inputSjSize), 0, 0x40, "CriMvPly: HeadAnalyInput");
	player->m_inputSj = analysis;
	if (analysis == 0)
	{
		criMvPly_Destroy(player);
		criErr_NotifyAll(0, "E05063006M : Can't create input SJ for header analyze input.", 0, 0, 0);
		return 0;
	}
	player->m_demuxOutputLimit = 8;
	CriUsfDmx* const dmx = criUsfDmx_Create(heap, 8);
	player->m_demux = dmx;
	if (dmx == 0)
	{
		criMvPly_Destroy(player);
		criErr_NotifyAll(0, "E05063007M : Can't create UsfDemux Handle.", 0, 0, 0);
		return 0;
	}
	CriSjObject* const output = criSj_CreateUniversal(heap, 0, 0x40);
	player->m_analysisSj = output;
	if (output == 0)
	{
		criMvPly_Destroy(player);
		criErr_NotifyAll(0, "E05063008M : Can't create output SJ for analyze header output.", 0, 0, 0);
		return 0;
	}
	player->m_bufferTime = 1.0f;
	player->m_demuxOutputs = 0;
	player->m_concatenating = 0;
	player->m_audioBufferSize = 0x4000;
	player->m_audioTrack = 100;
	player->m_frameNumber = -1;
	memset(&player->m_records[0], 0, sizeof(player->m_records));
	player->m_records[0].m_reading = 0;
	player->m_records[1].m_reading = 0;
	player->m_readRatio = 0.8f;
	player->m_recordsRead = 0;
	player->m_playingRecord = 0;
	player->m_decodeThreadMask = 0xFFFFFFFF;
	player->m_cridSeen = 0;
	player->m_error = 0;
	player->m_startFrame = 0;
	player->m_videoDecodeFrom = 0;
	player->m_alphaDecodeFrom = 0;
	player->m_videoAtStart = 0;
	player->m_alphaAtStart = 0;
	player->m_audioAtStart = 0;
	player->m_metaStage = 0;
	player->m_metaChunks = 0;
	player->m_metaSj = 0;
	player->m_videoMeta = 0;
	player->m_videoMetaSize = 0;
	player->m_videoMetaRecords = 0;
	player->m_alphaMeta = 0;
	player->m_alphaMetaSize = 0;
	player->m_alphaMetaRecords = 0;
	player->m_cueMeta = 0;
	player->m_cueMetaSize = 0;
	player->m_inputBufferSize = 0;
	player->m_inputFree = 0;
	player->m_inputWanted = 0;
	player->m_audioMode = 0;
	player->m_readingRecord = 1;
	player->m_valid = 1;
	player->m_audioSampleBytes = 2;
	return player;
}

void crimvply_IncrementStateLocked(CriMvPlayer* player)
{
	criCs_Enter(player->m_cs);
	crimvply_IncrementStateInCs(player);
	criCs_Leave(player->m_cs);
}

// the metadata stage: once its header is analysed the remaining input is copied and the demultiplexer restarts on the
// metadata buffer
int executeDecHdrStageMetaStart(CriMvPlayer* player)
{
	CriUsfDmx* const dmx = player->m_demux;
	criCs_Enter(player->m_cs);
	const int analysed = crimvply_AnalyseMetaHeader(player);
	criCs_Leave(player->m_cs);
	if (analysed != 1)
	{
		return 0;
	}
	copyRemainData(player, player->m_analysisSj, player->m_inputSj, player->m_metaSj);
	criUsfDmx_Stop(dmx);
	criSj_Reset(player->m_analysisSj);
	criUsfDmx_SetInputSj(dmx, player->m_metaSj);
	criUsfDmx_SetOutputSj(dmx, 0, player->m_analysisSj, 0, 0xFFFFFFFF);
	criUsfDmx_SetThrououtSwitch(dmx, 0);
	criUsfDmx_Start(dmx);
	return 1;
}

// reading the headers (busy flag): the stream header is decoded and kept (without metadata the stage becomes 3 and
// the player waits to prepare); else the metadata stage starts (stage 1, then 2) and the metadata is decoded
void executeMvPlyPlayingServer(CriMvPlayer* player)
{
	player->m_busy = 1;
	if (player->m_heldChunk.m_size != 0)
	{
		return;
	}
	const int stage = player->m_metaStage;
	if (stage == 0)
	{
		if (crimvply_DecodeHeaderAndKeep(player) != 1)
		{
			player->m_busy = 0;
			return;
		}
		if (player->m_header.m_video.m_metadataCount == 0)
		{
			player->m_metaStage = 3;
			player->m_state = CRIMVPLY_STATUS_WAIT_PREP;
			player->m_busy = 0;
			return;
		}
		player->m_metaStage = 1;
	}
	else if (stage != 1)
	{
		if (stage != 2)
		{
			player->m_busy = 0;
			return;
		}
	}
	if (stage != 2)
	{
		if (executeDecHdrStageMetaStart(player) != 1)
		{
			player->m_busy = 0;
			return;
		}
		player->m_metaStage = 2;
	}
	const int decoded = decodeMetaData(player);
	if (player->m_error != 1 && decoded == 1)
	{
		player->m_state = CRIMVPLY_STATUS_WAIT_PREP;
	}
	player->m_busy = 0;
}

// one step of the player: errors are noted; a stopping player (8) resets once its decoders are
// idle and no input is held (state 9); otherwise the demultiplexer and audio run and the header,
// preparation or playing server of the state
void crimvply_ExecuteInCs(CriMvPlayer* player)
{
	const int state = player->m_state;
	if (state == CRIMVPLY_STATUS_STOP || state == CRIMVPLY_STATUS_WAIT_STOP || state == CRIMVPLY_STATUS_PLAYEND || state == CRIMVPLY_STATUS_WAIT_PLAYEND)
	{
		return;
	}
	crimvply_CheckDecodeError(player);
	if (player->m_state == CRIMVPLY_STATUS_STOP_PROCESSING)
	{
		if (crimvply_IsDecodeIdle(player) == 1 && player->m_heldChunk.m_size == 0)
		{
			resetHandle(player);
			player->m_state = CRIMVPLY_STATUS_WAIT_STOP;
			player->m_stopRequested = 0;
		}
		return;
	}
	executeUsfServer(player);
	if (player->m_audioManager != 0)
	{
		criMvPlyAmng_ExecuteAudioServer(player->m_audioManager, player);
	}
	switch (player->m_state)
	{
	case CRIMVPLY_STATUS_DECHDR:
		executeMvPlyPlayingServer(player);
		return;
	case CRIMVPLY_STATUS_PREP:
		executeMvPlyPrepServer(player);
		return;
	case CRIMVPLY_STATUS_PLAYING:
		crimvply_CheckPlayEnd(player);
		return;
	}
}

extern "C"
{
	// one step of the player under its lock
	void criMvPly_Execute(CriMvPlayer* player)
	{
		CRITICAL_SECTION* const cs = player->m_cs;
		criCs_Enter(cs);
		crimvply_ExecuteInCs(player);
		criCs_Leave(player->m_cs);
	}
}
