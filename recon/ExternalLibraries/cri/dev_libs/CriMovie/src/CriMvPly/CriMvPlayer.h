// The CRI Sofdec2 movie player handle and the records it keeps (typed from crimvply_lib.c's uses; the
// field names come from the UTF header column names and error strings where those exist).
// Assumed: the names of the members no string names.
#pragma once
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriAllocators.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriSj/CriSjObjects.h"
#include "CriMvPlyStatus.h"

class CriMvEasyPlayer;
class _criheap_struct;
struct CriUsfDmx;

// a 64-bit time unit that is also written word by word
union CriMvTime
{
	unsigned __int64 m_value;
	struct
	{
		unsigned int m_low;
		unsigned int m_high;
	};
};

typedef void (*CriMvDataRequestCallback)(CriMvEasyPlayer* easy, void* user);
typedef void (*CriMvCuePointCallback)(CriMvEasyPlayer* easy, void* point, void* user);
// whether the frame is due at the time count / unit (1 show it, 0 not yet)
struct CriMvPlayerFrameInfo;
typedef int (*CriMvCompareFrameTimeCallback)(CriMvEasyPlayer* easy, const CriMvPlayerFrameInfo* frame, unsigned __int64 count, unsigned __int64 unit, void* user);

struct CriMvVideoHeader
{
	unsigned int m_width;           // +0x00
	unsigned int m_height;          // +0x04
	unsigned int m_dispWidth;       // +0x08
	unsigned int m_dispHeight;      // +0x0C
	unsigned int m_frameRate;       // +0x10 thousandths of a frame per second
	unsigned int m_totalFrames;     // +0x14
	unsigned int m_matWidth;        // +0x18
	unsigned int m_matHeight;       // +0x1C
	unsigned int m_screenWidth;     // +0x20
	unsigned int m_mpegCodec;       // +0x24
	unsigned int m_mpegDcPrecision; // +0x28
	unsigned int m_metadataCount;   // +0x2C
	unsigned int m_metadataSize;    // +0x30
};

struct CriMvAudioHeader
{
	unsigned int m_samplingRate;
	unsigned int m_channels;
	unsigned int m_totalSamples;
	unsigned int m_indexSize;       // in the streaming parameters: the audio buffer size
};

struct CriMvSubtitleHeader
{
	unsigned int m_valid;
	unsigned int m_channels;
	unsigned int m_timeUnit;
	unsigned int m_timeUnitHigh;
	unsigned int m_maxSize;
};

struct CriMvAlphaHeader
{
	unsigned int m_width;
	unsigned int m_height;
	unsigned int m_dispWidth;
	unsigned int m_dispHeight;
	unsigned int m_frameRate;
	unsigned int m_totalFrames;
	unsigned int m_alphaType;
	unsigned int m_metadataCount;
	unsigned int m_metadataSize;
};

struct CriMvCueHeader
{
	unsigned int m_valid;
	unsigned int m_metadataCount;
	unsigned int m_metadataSize;
	unsigned int m_totalPoints;
	unsigned int m_timeUnit;
	unsigned int m_timeUnitHigh;
};

// a stream's headers (0x2B0 bytes)
struct CriMvStreamHeader
{
	int m_valid;                        // +0x000
	unsigned int m_readBufferSize;      // +0x004
	unsigned int m_minBuffer;           // +0x008
	unsigned int m_bitRate;             // +0x00C
	unsigned int m_videoCount;          // +0x010
	CriMvVideoHeader m_video;           // +0x014
	unsigned int m_audioCount;          // +0x048
	CriMvAudioHeader m_audio[32];       // +0x04C
	unsigned int m_subtitleCount;       // +0x24C
	CriMvSubtitleHeader m_subtitle;     // +0x250
	unsigned int m_pad264;              // +0x264
	unsigned int m_alphaCount;          // +0x268
	CriMvAlphaHeader m_alpha;           // +0x26C
	unsigned int m_cueCount;            // +0x290
	unsigned int m_pad294;              // +0x294
	CriMvCueHeader m_cue;               // +0x298
};

// a concatenated stream's record (0x2C8 bytes): its headers and how many are still to arrive
struct CriMvStreamRecord : CriMvStreamHeader
{
	int m_reading;                      // +0x2B0
	int m_audioLeft;                    // +0x2B4
	int m_videoLeft;                    // +0x2B8
	int m_subtitleLeft;                 // +0x2BC
	int m_alphaLeft;                    // +0x2C0
	int m_cueLeft;                      // +0x2C4
};

// the streaming parameters (0x280 bytes) handed out and given back
struct CriMvStreamingParameters
{
	unsigned int is_playable;            // 0x00
	float buffering_time;                // 0x01
	unsigned int max_bitrate;             // 0x02
	unsigned int max_chunk_size;      // 0x03
	unsigned int min_buffer_size;           // 0x04
	unsigned int num_video;          // 0x05
	unsigned int max_width;               // 0x06
	unsigned int max_height;              // 0x07
	unsigned int disp_width;           // 0x08
	unsigned int disp_height;          // 0x09
	unsigned int num_frame_pool;        // 0x0A
	unsigned int framerate;           // 0x0B
	unsigned int total_frames;         // 0x0C
	unsigned int material_width;            // 0x0D
	unsigned int material_height;           // 0x0E
	unsigned int screen_width;         // 0x0F
	unsigned int codec_type;           // 0x10
	unsigned int codec_dc_option;     // 0x11
	unsigned int num_audio;          // 0x12
	unsigned int track_play_audio;          // 0x13
	CriMvAudioHeader audio_prm[32];       // 0x14
	unsigned int num_subtitle;    // 0x94
	unsigned int channel_play_subtitle;     // 0x95
	unsigned int max_subtitle_size;     // 0x96
	unsigned int num_alpha;          // 0x97
	unsigned int alpha_max_width;          // 0x98
	unsigned int alpha_max_height;         // 0x99
	unsigned int alpha_disp_width;      // 0x9A
	unsigned int alpha_disp_height;     // 0x9B
	unsigned int alpha_framerate;      // 0x9C
	unsigned int alpha_total_frames;    // 0x9D
	unsigned int alpha_type;           // 0x9E
	unsigned int seekinfo_flag;         // 0x9F
};

// the frame information the player hands out (0x40 bytes)
struct CriMvPlayerFrameInfo
{
	unsigned char* m_image;         // +0x00 the destination buffer, when converted
	int m_frameId;                      // +0x04
	unsigned int m_width;               // +0x08
	unsigned int m_height;              // +0x0C
	unsigned int m_pitch;               // +0x10
	unsigned int m_dispWidth;           // +0x14
	unsigned int m_dispHeight;          // +0x18
	unsigned int m_frameRate;           // +0x1C
	unsigned __int64 m_time;            // +0x20, m_time / m_timeUnit seconds
	unsigned __int64 m_timeUnit;        // +0x28
	unsigned int m_concatIndex;         // +0x30
	unsigned int m_cscFlag;             // +0x34
	unsigned int m_alphaValue;          // +0x38
	unsigned int m_unused3C;            // +0x3C
};

// a cue point of the event table (0x28 bytes)
struct CriMvCuePoint
{
	const unsigned char* m_name;        // +0x00 the UTF data value (m_nameSize bytes)
	unsigned int m_nameSize;            // +0x04
	unsigned __int64 m_time;            // +0x08
	union
	{
		unsigned __int64 m_timeUnit64;  // +0x10
		struct
		{
			unsigned int m_timeUnit;
			unsigned int m_timeUnitHigh;
		};
	};
	unsigned int m_type;                // +0x18
	const unsigned char* m_parameter;   // +0x1C the UTF data value (m_parameterSize bytes)
	unsigned int m_parameterSize;       // +0x20
	int m_fired;                        // +0x24
};

struct CriMvCuePointInfo
{
	unsigned int m_count;               // +0x00
	CriMvCuePoint* m_points;            // +0x04
};

struct CriMvPlayer;
struct CriVmpv;
struct CriMvPlyAmngObj;
// the audio manager's callback with each audio header chunk (recordAudioHeaderCb): 1 to go on
// what a wave fetch gives back besides the samples (crimvply_AudioCall*): the channels, the samples
// copied and the track's sampling rate
struct CriMvPlyWaveInfo
{
	unsigned int m_channels;            // +0x0
	unsigned int m_samples;             // +0x4
	unsigned int m_samplingRate;        // +0x8
};

// a subtitle as the player hands it out (0x38 bytes, crimvply_GetContents): the text, its size,
// its channel, the chunk's time unit, time and duration (sign-extended), the frame number it came
// with and its time from the start of the concatenated stream
struct CriMvPlySubtitle
{
	const unsigned char* m_text;        // +0x00
	unsigned int m_size;                // +0x04
	unsigned int m_channel;             // +0x08
	unsigned int m_unknownC;            // +0x0C (not written)
	__int64 m_timeUnit;                 // +0x10
	unsigned __int64 m_start;           // +0x18
	__int64 m_duration;                 // +0x20
	unsigned int m_frame;               // +0x28
	unsigned int m_unknown2C;           // +0x2C (not written)
	__int64 m_time;                     // +0x30
};

typedef int (*CriMvPlyAmngHeaderCallback)(CriMvPlayer* player, const CriSjChunk* chunk, unsigned char track);

// the player handle (0xC00 bytes)
struct CriMvPlayer
{
	int m_valid;                        // +0x000
	int m_state;                        // +0x004
	int m_stopRequested;                // +0x008
	int m_busy;                         // +0x00C
	int m_demuxStopRequested;           // +0x010
	void* m_csWork;                     // +0x014
	CRITICAL_SECTION* m_cs;              // +0x018
	unsigned int m_pad01C;              // +0x01C
	CriMvStreamRecord m_records[2];     // +0x020
	unsigned short m_readingRecord;     // +0x5B0
	unsigned short m_pad5B2;            // +0x5B2
	int m_recordsRead;                  // +0x5B4
	unsigned int m_playingRecord;       // +0x5B8
	unsigned int m_pad5BC;              // +0x5BC
	CriMvStreamHeader m_header;         // +0x5C0
	int m_headerChunks;                 // +0x870
	float m_bufferTime;                 // +0x874
	unsigned int m_pad878;              // +0x878
	unsigned int m_audioBufferSize;     // +0x87C
	int m_audioTrack;                   // +0x880
	unsigned int m_decodeThreadMask;    // +0x884
	int m_hasWorkBuffer;                // +0x888
	CriMvStreamingParameters m_params;      // +0x88C
	int m_concatenating;                // +0xB0C
	int m_cridSeen;                     // +0xB10
	CriUsfDmx* m_demux;                 // +0xB14
	unsigned int m_demuxOutputLimit;    // +0xB18
	unsigned int m_demuxOutputs;        // +0xB1C
	CriSjObject* m_inputSj;             // +0xB20
	CriSjObject* m_analysisSj;          // +0xB24
	CriSjObject* m_readSj;              // +0xB28
	CriSjChunk m_heldChunk;             // +0xB2C
	CriSjObject* m_concatenatedSj;      // +0xB34
	_criheap_struct* m_heap;                       // +0xB38
	unsigned int m_inputSjSize;         // +0xB3C
	_criheap_struct* m_localHeap;                  // +0xB40
	unsigned int m_localHeapSize;       // +0xB44
	void* m_localHeapBuffer;            // +0xB48
	_criheap_struct* m_workHeap;                   // +0xB4C
	unsigned int m_readBufferSize;      // +0xB50
	unsigned int m_readBufferExtra;     // +0xB54
	unsigned int m_videoStreamId;       // +0xB58
	unsigned int m_videoChannel;        // +0xB5C
	CriVmpv* m_video;                   // +0xB60
	CriMvPlyAmngObj* m_audioManager;    // +0xB64
	int m_audioMode;                    // +0xB68
	unsigned int m_audioSampleBytes;    // +0xB6C
	_criheap_struct* m_audioHeap;       // +0xB70 the heap the extra audio decoder came from
	CriSjObject* m_subtitleSj;          // +0xB74
	int m_frameNumber;                  // +0xB78
	unsigned int m_subtitleChannel;     // +0xB7C
	unsigned int m_alphaStreamId;       // +0xB80
	unsigned int m_alphaChannel;        // +0xB84
	CriVmpv* m_alpha;                   // +0xB88 (an alpha interface handle; the player also calls criVdec on it)
	unsigned int m_decoderBufferSize;   // +0xB8C
	unsigned int m_decoderReadSize;     // +0xB90
	unsigned char* m_decoderBuffer;     // +0xB94
	int m_startFrame;                   // +0xB98
	int m_videoDecodeFrom;              // +0xB9C
	int m_alphaDecodeFrom;              // +0xBA0
	int m_videoAtStart;                 // +0xBA4
	int m_alphaAtStart;                 // +0xBA8
	int m_audioAtStart;                 // +0xBAC
	int m_metaStage;                    // +0xBB0
	int m_metaSjSize;                   // +0xBB4
	CriSjObject* m_metaSj;              // +0xBB8
	int m_metaChunks;                   // +0xBBC
	const unsigned char* m_videoMeta;   // +0xBC0
	unsigned int m_videoMetaSize;       // +0xBC4
	int m_videoMetaRecords;             // +0xBC8
	const unsigned char* m_alphaMeta;   // +0xBCC
	unsigned int m_alphaMetaSize;       // +0xBD0
	int m_alphaMetaRecords;             // +0xBD4
	const unsigned char* m_cueMeta;     // +0xBD8
	unsigned int m_cueMetaSize;         // +0xBDC
	CriMvCuePointInfo m_cuePointInfo;   // +0xBE0 (executeCuePointServer reads it through one pointer)
	unsigned int m_inputBufferSize;     // +0xBE8
	unsigned int m_inputFree;           // +0xBEC
	unsigned int m_inputWanted;         // +0xBF0
	float m_readRatio;                  // +0xBF4
	int m_error;                        // +0xBF8
	unsigned int m_padBFC;              // +0xBFC
};
