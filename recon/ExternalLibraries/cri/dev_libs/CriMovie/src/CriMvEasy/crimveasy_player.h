#pragma once
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvPly/CriMvPlayer.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/CriMvEasyFileReaderMem.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriAllocator.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/CriMvSoundInterface.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/CriMvSystemTimerInterface.h"

class CriError;

// base CriAllocator at +0x8
class CriMvEasyPlayer : public CriAllocator
{
public:
    virtual ~CriMvEasyPlayer(); // 0x008F89C0

    enum Status { MVEASY_STATUS_STOP = 0, MVEASY_STATUS_DECHDR = 1, MVEASY_STATUS_WAIT_PREP = 2, MVEASY_STATUS_PREP = 3, MVEASY_STATUS_READY = 4, MVEASY_STATUS_PLAYING = 5, MVEASY_STATUS_PLAYEND = 6, MVEASY_STATUS_ERROR = 7 };  // the names: CRI Movie 2.68 (CriMvEasyPlayer::Status); the game's values agree (GetStatus)
    CriMvPlayer *mvply; // +0x8
    _criheap_struct *heap; // +0xC
    int user_stmprm_flag; // +0x10
    CriMvStreamingParameters stmprm; // +0x14
    unsigned char m_pad294[0x44]; // +0x294
    CriMvFileReaderInterface *freader; // +0x2D8
    CriMvSoundInterface *sndout; // +0x2DC
    CriMvSystemTimerInterface *stimer; // +0x2E0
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
    void *sbtbuf; // +0x3D0
    int input_src; // +0x3D4
    CriMvFileReaderInterface *ext_reader; // +0x3D8
    CriMvEasyFileReaderMem *mem_reader; // +0x3DC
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
    CriMvSoundInterface *if_subaudio; // +0x50C
    int usr_subaudio_track; // +0x510
    int attached_subaudio_track; // +0x514
    CriMvDataRequestCallback cbfunc_file_request; // +0x518
    void *usrobj_file_request; // +0x51C
    CriMvCompareFrameTimeCallback cbfunc_compare_ftime; // +0x520
    void *usrobj_compare_ftime; // +0x524
    int seek_frame_id; // +0x528
    unsigned char m_pad52C[0x4]; // +0x52C
    unsigned __int64 seek_byte; // +0x530
    CriMvCuePointCallback cbfunc_cuepoint; // +0x538
    void *usrobj_cuepoint; // +0x53C
    int compare_mode; // +0x540
    float accuracy_system_tmr_msec; // +0x544
    float accuracy_audio_tmr_msec; // +0x548
    float fluctuation_system; // +0x54C
    float fluctuation_adjust; // +0x550
    int req_stop_modules; // +0x554
    int error_flag; // +0x558
    int req_start_modules; // +0x55C
    void SetLoop(int loop, CriError &err);
    void SetFile(const char *path, CriError &err);
    void Prepare(CriError &err);
    void Start(CriError &err);
    int IsNextFrameOnTime(CriError &err);
    int GetFrameOnTimeAsARGB32(unsigned char *image, unsigned int pitch, unsigned int size, CriMvPlayerFrameInfo *frame, CriError &err);
    void Destroy(CriError &err);
    void resetHandleParameters();
    void crimveasy_SetSeekInfo();
    int adjustNumTrackAudioOut();
    int Update(CriError &err);
    void Stop(CriError &err);
    void GetTime(unsigned __int64 &time, unsigned __int64 &unit, CriError &err);
    void executeLoopServer();
    int isAvailableCenterVoice();
    int isAvailableSubAudio();
    int attachCenterVoice();
    int attachSubAudioHandle();
    void initializeHandleParameters();
    void freeAndDestroyModules();
    void executeReadEndServer();
    void executeFileOpenServer();
    void Resume(CriError &err);

    void SetCompareFrameTimeCallback(CriMvCompareFrameTimeCallback, void*, CriError&);  // 0x008F6400
    // IsNextFrameOnTime(CriError&);  // 0x008F6850
    // GetFrameOnTimeAsARGB32(unsigned char*, unsigned int, unsigned int, CriMvPlayerFrameInfo*, CriError&);  // 0x008F6920
    // resetHandleParameters();  // 0x008F6970
    // Destroy(CriError&);  // 0x008F6A10
    int GetStatus(CriError&);  // 0x008F6A70 [scored]
    // crimveasy_SetSeekInfo();  // 0x008F70A0
    // adjustNumTrackAudioOut();  // 0x008F7270
    void startModules();  // 0x008F7290
    void setNormalErrorStatus();  // 0x008F7300
    int closeFileIfOpening();  // 0x008F7360
    // Update(CriError&);  // 0x008F73E0
    // Stop(CriError&);  // 0x008F7430
    int GetMasterTimer(CriError&);  // 0x008F7480 [scored]
    // GetTime(unsigned __int64&, unsigned __int64&, CriError&);  // 0x008F7530 [file-fp]
    int GetMovieInfo(CriMvStreamingParameters&, CriError&);  // 0x008F7630
    // executeLoopServer();  // 0x008F76D0
    int isEndReadFile();  // 0x008F7750
    // isAvailableCenterVoice();  // 0x008F7790
    // isAvailableSubAudio();  // 0x008F77D0
    // attachCenterVoice();  // 0x008F7810
    // attachSubAudioHandle();  // 0x008F7840
    void executeCuePointServer();  // 0x008F7870 [file-fp]
    void crimveasy_occurError(const char*);  // 0x008F7A60
    void crimveasy_occurWarning(void*, const char*, unsigned int);  // 0x008F7A90
    void crimveasy_copyToGlobalErrMsg(const char*, const char*);  // 0x008F7AB0
    // initializeHandleParameters();  // 0x008F7B20
    int isCompleteStopModules();  // 0x008F7E30
    // freeAndDestroyModules();  // 0x008F7F60
    void SyncMasterTimer(CriError&);  // 0x008F7FF0 [fp-callees]
    void startInputAndDecoding();  // 0x008F83C0
    void GetStreamingParameters(CriMvStreamingParameters&, CriError&);  // 0x008F84A0
    void supplyDataFromStreamer();  // 0x008F8500
    // executeReadEndServer();  // 0x008F86B0
    void executeFileCloseServer();  // 0x008F8750
    // executeFileOpenServer();  // 0x008F8850
    int allocAndCreateModules();  // 0x008F8B10
    // Resume(CriError&);  // 0x008F8DA0
    void executeUpdate(CriError&);  // 0x008F8DE0

    // Not laid out as real members (multiple bases); flat view from offset 0:
    //   +0x000  undefined * * (4 bytes, seen in 1)
    //   +0x008  int          (4 bytes, seen in 5)
    //   +0x00C  undefined4   (4 bytes, seen in 2)
    //   +0x010  int          (4 bytes, seen in 2)
    //   +0x014  int          (4 bytes, seen in 2)
    //   +0x040  int          (4 bytes, seen in 2)
    //   +0x05C  int          (4 bytes, seen in 4)
    //   +0x060  int          (4 bytes, seen in 9)
    //   +0x268  undefined4   (4 bytes, seen in 2)
    //   +0x26C  undefined4   (4 bytes, seen in 2)
    //   +0x2D8  int *        (4 bytes, seen in 5)
    //   +0x2DC  int *        (4 bytes, seen in 7)
    //   +0x2E0  int *        (4 bytes, seen in 5)
    //   +0x2E4  int          (4 bytes, seen in 3)
    //   +0x2E8  undefined4   (4 bytes, seen in 7)
    //   +0x2EC  int          (4 bytes, seen in 1)
    //   +0x2F0  int          (4 bytes, seen in 1)
    //   +0x2F4  int          (4 bytes, seen in 1)
    //   +0x2F8  undefined4   (4 bytes, seen in 2)
    //   +0x300  undefined4   (4 bytes, seen in 2)
    //   +0x304  int          (4 bytes, seen in 2)
    //   +0x310  uint         (4 bytes, seen in 2)
    //   +0x314  uint         (4 bytes, seen in 2)
    //   +0x318  undefined4   (4 bytes, seen in 4)
    //   +0x31C  uint         (4 bytes, seen in 1)
    //   +0x320  uint         (4 bytes, seen in 3)
    //   +0x324  uint         (4 bytes, seen in 2)
    //   +0x328  uint         (4 bytes, seen in 2)
    //   +0x32C  uint         (4 bytes, seen in 2)
    //   +0x330  int          (4 bytes, seen in 2)
    //   +0x334  int          (4 bytes, seen in 2)
    //   +0x338  int          (4 bytes, seen in 4)
    //   +0x33C  int          (4 bytes, seen in 4)
    //   +0x340  int          (4 bytes, seen in 3)
    //   +0x348  undefined4   (4 bytes, seen in 1)
    //   +0x34C  undefined4   (4 bytes, seen in 1)
    //   +0x350  undefined4   (4 bytes, seen in 1)
    //   +0x354  undefined4   (4 bytes, seen in 1)
    //   +0x358  int          (4 bytes, seen in 1)
    //   +0x35C  int          (4 bytes, seen in 1)
    //   +0x360  undefined4   (4 bytes, seen in 1)
    //   +0x364  undefined4   (4 bytes, seen in 1)
    //   +0x368  uint         (4 bytes, seen in 1)
    //   +0x36C  int          (4 bytes, seen in 1)
    //   +0x370  undefined4   (4 bytes, seen in 1)
    //   +0x374  uint         (4 bytes, seen in 1)
    //   +0x378  float        (4 bytes, seen in 2)
    //   +0x37C  uint         (4 bytes, seen in 2)
    //   +0x380  uint         (4 bytes, seen in 2)
    //   +0x384  uint         (4 bytes, seen in 2)
    //   +0x388  undefined4   (4 bytes, seen in 2)
    //   +0x3C8  undefined4   (4 bytes, seen in 1)
    //   +0x3CC  undefined4   (4 bytes, seen in 1)
    //   +0x3D0  int          (4 bytes, seen in 2)
    //   +0x3E0  int          (4 bytes, seen in 6)
    //   +0x3E4  int          (4 bytes, seen in 3)
    //   +0x3E8  undefined4   (4 bytes, seen in 3)
    //   +0x4F4  undefined4   (4 bytes, seen in 1)
    //   +0x4FC  int          (4 bytes, seen in 1)
    //   +0x50C  int *        (4 bytes, seen in 7)
    //   +0x510  int          (4 bytes, seen in 2)
    //   +0x514  int          (4 bytes, seen in 7)
    //   +0x518  undefined *  (4 bytes, seen in 1)
    //   +0x51C  undefined4   (4 bytes, seen in 1)
    //   +0x528  int          (4 bytes, seen in 3)
    //   +0x538  undefined *  (4 bytes, seen in 2)
    //   +0x53C  undefined4   (4 bytes, seen in 2)
    //   +0x554  int          (4 bytes, seen in 7)
    //   +0x558  int          (4 bytes, seen in 8)
    //   +0x55C  int          (4 bytes, seen in 1)
};

class CriMvFileReaderInterface;
CriMvEasyPlayer* crimveasy_Create(_criheap_struct* heap, CriMvFileReaderInterface* reader, CriMvSystemTimerInterface* timer, CriMvSoundInterface* sound, CriError& err);   // 0x008F89F0
