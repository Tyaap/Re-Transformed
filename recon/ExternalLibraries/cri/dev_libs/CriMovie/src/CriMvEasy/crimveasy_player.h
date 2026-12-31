#pragma once
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvPly/CriMvPlayer.h"
#include "CriMvEasyFileReaderMem.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriAllocator.h"
#include "CriMvSoundInterface.h"
#include "CriMvSystemTimerInterface.h"

class CriError;

// base CriAllocator
class CriMvEasyPlayer : public CriAllocator
{
public:
	virtual ~CriMvEasyPlayer(); // 0x008F89C0

	// the names: CRI Movie 2.68 (CriMvEasyPlayer::Status); the game's values agree (GetStatus)
	enum Status { MVEASY_STATUS_STOP = 0, MVEASY_STATUS_DECHDR = 1, MVEASY_STATUS_WAIT_PREP = 2, MVEASY_STATUS_PREP = 3, MVEASY_STATUS_READY = 4,
		MVEASY_STATUS_PLAYING = 5, MVEASY_STATUS_PLAYEND = 6, MVEASY_STATUS_ERROR = 7 };
	CriMvPlayer* mvply; // +0x8
	_criheap_struct* heap; // +0xC
	int user_stmprm_flag; // +0x10
	CriMvStreamingParameters stmprm; // +0x14
	unsigned char m_pad294[0x44]; // +0x294
	CriMvFileReaderInterface* freader; // +0x2D8
	CriMvSoundInterface* sndout; // +0x2DC
	CriMvSystemTimerInterface* stimer; // +0x2E0
	int timertype; // +0x2E4
	int pre_ezstat; // +0x2E8
	int req_decode_header_flag; // +0x2EC
	int req_prepare_flag; // +0x2F0
	int pause_flag; // +0x2F4
	unsigned int npools; // +0x2F8
	unsigned int track_play_audio; // +0x2FC
	int num_track_audio_data; // +0x300
	int num_track_audio_out; // +0x304
	int loop_flag; // +0x308
	unsigned char m_pad30C[0x4]; // +0x30C
	unsigned __int64 time_count; // +0x310
	CriMvTime time_unit; // +0x318
	__int64 total_read; // +0x320
	__int64 fsize_byte; // +0x328
	CriSjChunk read_crick; // +0x330
	int exe_open; // +0x338
	int exe_close; // +0x33C
	int exe_read; // +0x340
	unsigned char m_pad344[0x4]; // +0x344
	unsigned __int64 time_syslog_count; // +0x348
	unsigned __int64 time_syslog_unit; // +0x350
	unsigned __int64 time_ofs_count; // +0x358
	unsigned __int64 time_ofs_unit; // +0x360
	unsigned __int64 time_prev_audio_count; // +0x368
	unsigned __int64 time_prev_audio_unit; // +0x370
	float user_buffering_sec; // +0x378
	unsigned int user_max_bitrate; // +0x37C
	unsigned int user_max_chunk_size; // +0x380
	unsigned int user_min_buffer_size; // +0x384
	int usr_subtitle_channel; // +0x388
	unsigned char m_pad38C[0x4]; // +0x38C
	unsigned char sbtinfo[0x38]; // +0x390
	int sbt_start_msec; // +0x3C8
	int sbt_end_msec; // +0x3CC
	void* sbtbuf; // +0x3D0
	int input_src; // +0x3D4
	CriMvFileReaderInterface* ext_reader; // +0x3D8
	CriMvEasyFileReaderMem* mem_reader; // +0x3DC
	int input_mode; // +0x3E0
	int supply_stat; // +0x3E4
	int change_file_mode; // +0x3E8
	char file_name[0x100]; // +0x3EC
	int dataptr; // +0x4EC
	int datasize; // +0x4F0
	int terminate_flag; // +0x4F4
	int reinput_cnt; // +0x4F8
	int is_ready_next_data; // +0x4FC
	unsigned int center_ch; // +0x500
	int usr_voice_track; // +0x504
	int voice_attached_track; // +0x508
	CriMvSoundInterface* if_subaudio; // +0x50C
	int usr_subaudio_track; // +0x510
	int attached_subaudio_track; // +0x514
	CriMvDataRequestCallback cbfunc_file_request; // +0x518
	void* usrobj_file_request; // +0x51C
	CriMvCompareFrameTimeCallback cbfunc_compare_ftime; // +0x520
	void* usrobj_compare_ftime; // +0x524
	int seek_frame_id; // +0x528
	unsigned char m_pad52C[0x4]; // +0x52C
	unsigned __int64 seek_byte; // +0x530
	CriMvCuePointCallback cbfunc_cuepoint; // +0x538
	void* usrobj_cuepoint; // +0x53C
	int compare_mode; // +0x540
	float accuracy_system_tmr_msec; // +0x544
	float accuracy_audio_tmr_msec; // +0x548
	float fluctuation_system; // +0x54C
	float fluctuation_adjust; // +0x550
	int req_stop_modules; // +0x554
	int error_flag; // +0x558
	int req_start_modules; // +0x55C
	void SetLoop(int loop, CriError& err);
	void SetFile(const char* path, CriError& err);
	void Prepare(CriError& err);
	void Start(CriError& err);
	int IsNextFrameOnTime(CriError& err);  // 0x008F6850
	int GetFrameOnTimeAsARGB32(unsigned char* image, unsigned int pitch, unsigned int size, CriMvPlayerFrameInfo* frame, CriError& err);  // 0x008F6920
	void Destroy(CriError& err);  // 0x008F6A10
	void resetHandleParameters();  // 0x008F6970
	void crimveasy_SetSeekInfo();  // 0x008F70A0
	int adjustNumTrackAudioOut();  // 0x008F7270
	int Update(CriError& err);  // 0x008F73E0
	void Stop(CriError& err);  // 0x008F7430
	void GetTime(unsigned __int64& time, unsigned __int64& unit, CriError& err);  // 0x008F7530
	void executeLoopServer();  // 0x008F76D0
	int isAvailableCenterVoice();  // 0x008F7790
	int isAvailableSubAudio();  // 0x008F77D0
	int attachCenterVoice();  // 0x008F7810
	int attachSubAudioHandle();  // 0x008F7840
	void initializeHandleParameters();  // 0x008F7B20
	void freeAndDestroyModules();  // 0x008F7F60
	void executeReadEndServer();  // 0x008F86B0
	void executeFileOpenServer();  // 0x008F8850
	void Resume(CriError& err);  // 0x008F8DA0

	void SetCompareFrameTimeCallback(CriMvCompareFrameTimeCallback callback, void* user, CriError& err);  // 0x008F6400
	int GetStatus(CriError& err);  // 0x008F6A70
	void startModules();  // 0x008F7290
	void setNormalErrorStatus();  // 0x008F7300
	int closeFileIfOpening();  // 0x008F7360
	int GetMasterTimer(CriError& err);  // 0x008F7480
	int GetMovieInfo(CriMvStreamingParameters& params, CriError& err);  // 0x008F7630
	int isEndReadFile();  // 0x008F7750
	void executeCuePointServer();  // 0x008F7870
	void crimveasy_occurError(const char* message);  // 0x008F7A60
	void crimveasy_occurWarning(void* object, const char* message, unsigned int code);  // 0x008F7A90
	void crimveasy_copyToGlobalErrMsg(const char* message, const char* detail);  // 0x008F7AB0
	int isCompleteStopModules();  // 0x008F7E30
	void SyncMasterTimer(CriError& err);  // 0x008F7FF0
	void startInputAndDecoding();  // 0x008F83C0
	void GetStreamingParameters(CriMvStreamingParameters& params, CriError& err);  // 0x008F84A0
	void supplyDataFromStreamer();  // 0x008F8500
	void executeFileCloseServer();  // 0x008F8750
	int allocAndCreateModules();  // 0x008F8B10
	void executeUpdate(CriError& err);  // 0x008F8DE0
};

class CriMvFileReaderInterface;
CriMvEasyPlayer* crimveasy_Create(_criheap_struct* heap, CriMvFileReaderInterface* reader, CriMvSystemTimerInterface* timer, CriMvSoundInterface* sound,
	CriError& err);  // 0x008F89F0
