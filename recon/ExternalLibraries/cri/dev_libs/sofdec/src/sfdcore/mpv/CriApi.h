#pragma once
// Hand-maintained.
//
// The CRI library's C functions that its files call from one another: ONE declaration each, the
// definition's own. C names carry no parameter types, so a file declaring its own copy links even
// when the copy is wrong (a too-small out struct, a missing parameter, char vs int results). Never
// declare a CRI function locally: add it here.

#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriAdxDec/CriAdx.h"
#include "CriAllocators.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriHeap.h"
#include "CriMpvDecoder.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvPly/CriMvPlayer.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvPly/CriMvPlyAmng.h"
#include "ExternalLibraries/cri/dev_libs/adx/src/sj/CriSj.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriSj/CriSjObjects.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriUtf/CriUtfRtv.h"

struct CriDelegateObj;
struct CriUsfDmx;
struct CriVdecInterface;
struct CriCftTable;

// criMvPly's library work (cleared as a whole at the first initialisation): the times it was
// initialised, the work of its lock and the lock
struct CriMvPlyLibWork
{
	int m_initCount;  // +0x0
	unsigned char m_csWork[0x48];  // +0x4
	CRITICAL_SECTION* m_cs;  // +0x4C
};

extern "C"
{
	typedef void (*CriDelegateFn)(void* argument);
	typedef void (*CriErrCallback)(const char* message, unsigned int a, unsigned int b, void* object);

	// cri_adec.cpp
	void criAdec_AttachAdxCodec(CriAdec* adec);
	CriAdec* criAdec_Create(_criheap_struct* heap, int channels, int floatOutput);
	void criAdec_Destroy(CriAdec* adec);
	int criAdec_Execute(CriAdec* adec);
	int criAdec_GetStatus(const CriAdec* adec);
	void criAdec_Initialize();
	void criAdec_Finalize();  // 0x0075B850 (empty body)
	void criAdec_SetInputSj(CriAdec* adec, CriSjObject* sj);
	void criAdec_InsertDummyHeader(CriAdec* adec, int channels, unsigned int rate, unsigned int samples);
	void criAdec_SetInputEnd(CriAdec* adec);
	void criAdec_Start(CriAdec* adec);
	void criAdec_Stop(CriAdec* adec);

	// cri_adxdec.cpp
	int criAdxDecCore_DecodeFloat32(CriAdxDecCore* core, int samples, const unsigned char* data, unsigned int size, int* used, unsigned int channels,
		float** buffers, unsigned int room);
	int criAdxDecCore_DecodeSint16(CriAdxDecCore* core, int samples, const unsigned char* data, unsigned int size, int* used, unsigned int channels,
		short** buffers, unsigned int room);
	void criAdxDecCore_Reset(void* core);
	void criAdxDecCore_SetCutoffFreqency(CriAdxDecCore* core, unsigned int cutoff, unsigned int rate);
	void criAdxDecCore_SetDlyVal(CriAdxDecCore* core, int channel, short first, short second);
	void criAdxDecCore_SetEncryptionKey(CriAdxDecCore* core, short key, short multiplier, short increment);
	void criAdxDecCore_SetNumChan(CriAdxDecCore* core, char channels);
	unsigned int criAdxDec_DecodeHeader(const unsigned char* data, unsigned int len, CriAdxHeader* header);

	// cri_cft.cpp
	void CFT_Init();
	void criCft_ConvertAlpha(const CriMvPlyYuvBuffers* source, const CriMvPlyImageBuffer* target, const unsigned char* const* table);
	void criCft_ConvertYcc420ToArgb8888(const CriMvPlyYuvBuffers* source, const CriMvPlyImageBuffer* target, const CriCftTable* const* table);
	void criCft_InitAlpha();

	// cri_cft_init.cpp
	void CFT_Ycc420plnTo8888CombiInit();
	void CFT_Ycc420plnToArgb8888Init();
	void CFT_Ycc420plnToArgb8888IntInit();
	void CFT_Ycc420plnToArgb8888PrgInit();
	void CFT_Ycc420plnToRgb555Init();
	void CFT_Ycc420plnToRgb565Init();
	int cft_IsMmx();
	int cft_IsSse();
	int cft_IsSse2();

	// cri_cs.cpp
	CRITICAL_SECTION* criCs_Create(void* work, unsigned int size);
	void criCs_Destroy(CRITICAL_SECTION* cs);
	void criCs_Enter(CRITICAL_SECTION* cs);
	void criCs_Leave(CRITICAL_SECTION* cs);
	void* criFixedAllocator_Allocate(CriFixedAllocator* allocator, unsigned int size, unsigned int align);
	void criFixedAllocator_Create(void* work, unsigned int size, CriFixedAllocator* allocator);
	void criFixedAllocator_Destroy(CriFixedAllocator* allocator);
	void* crihnmanager_AllocHandle(CriHnManager* manager);
	void crihnmanager_FreeHandle(CriHnManager* manager, void* handle);

	// cri_delegate.cpp
	CriDelegateObj* CRIDLG_Create(void* work, unsigned int size);
	void CRIDLG_Destroy(CriDelegateObj* dlg);
	void CRIDLG_EndInvoke(CriDelegateObj* dlg, int call);
	void CRIDLG_Finish();
	void CRIDLG_Init();
	void CRIDLG_SetAffinity(CriDelegateObj* dlg, unsigned int mask);
	int CRIDLG_TryBeginInvoke(CriDelegateObj* dlg, CriDelegateFn function, void* argument);

	// cri_error.cpp
	void criBaseVersion_ImplantVersionInformation();
	void criErr_Notify(int level, const char* message);
	void criErr_Notify1(int level, const char* message, unsigned int a);
	void criErr_Notify2(int level, const char* message, unsigned int a, unsigned int b);
	void criErr_NotifyAll(int level, const char* message, unsigned int a, unsigned int b, void* object);
	void criErr_NotifyGeneric(int level, const char* code, int error);
	void criErr_SetCallback(CriErrCallback callback);

	// cri_heap.cpp
	void* criHeap_Alloc(_criheap_struct* heap, int size, const char* name, int align, int kind);
	void* criHeap_AllocFix(_criheap_struct* heap, int size, const char* name, int align);
	_criheap_struct* criHeap_Create(void* memory, int size);
	void criHeap_Destroy(_criheap_struct* heap);
	int criHeap_Free(_criheap_struct* heap, void* memory);
	int criHeap_GetPeakUsedSize(const _criheap_struct* heap);
	void criheap_finalize();
	void criheap_initialize();

	// cri_hn_manager.cpp
	void* criHn_Alloc();
	void criHn_Free(void* handle);

	// cri_sj.cpp
	void criSj_Destroy(CriSjObject* sj);
	void criSj_GetChunk(CriSjObject* sj, int lane, unsigned int bytes, CriSjChunk* chunk);
	void criSj_GetInputChunk(CriSjObject* sj, CriSjChunk* chunk);
	int criSj_GetTotalSize(CriSjObject* sj, int lane);
	void criSj_PutChunk(CriSjObject* sj, int lane, CriSjChunk* chunk);
	void criSj_PutInputChunk(CriSjObject* sj, const CriSjChunk* chunk, unsigned int used);
	void criSj_Reset(CriSjObject* sj);
	void criSj_SplitChunk(const CriSjChunk* chunk, unsigned int len, CriSjChunk* first, CriSjChunk* rest);
	void criSj_UngetChunk(CriSjObject* sj, int lane, CriSjChunk* chunk);

	// cri_sjrbf.cpp
	int criSjRbf_CalculateWorkSize(const CriSjRbfConfig* config);
	CriSjRbf* criSjRbf_Create(const CriSjRbfConfig* config, void* work, int size);
	void criSj_DestroyCs(CriSjObject* sj);
	void criSjRbf_Reset(CriSjObject* object);
	void criSjRbf_GetChunk(CriSjObject* object, int lane, unsigned int bytes, CriSjChunk* chunk);
	void criSjRbf_PutChunk(CriSjObject* object, int lane, CriSjChunk* chunk);
	void criSjRbf_UngetChunk(CriSjObject* object, int lane, CriSjChunk* chunk);
	int criSjRbf_GetTotalSize(CriSjObject* object, int lane);

	// cri_sjrbf_criheap.cpp
	void criAdec_SetOutputSj(CriAdec* adec, int channel, CriSjObject* sj);
	CriSjRbf* criSj_CreateRingBuffer(_criheap_struct* heap, int size, int extra, int align, const char* name);

	// cri_sjuni.cpp
	int criSjUni_CalculateWorkSize(const CriSjUniConfig* config);
	CriSjUni* criSjUni_Create(const CriSjUniConfig* config, void* work, int size);
	int criSjUni_GetNumChainPool(CriSjUni* sj);
	void criSjUni_Reset(CriSjObject* object);
	void criSjUni_GetChunk(CriSjObject* object, int lane, unsigned int bytes, CriSjChunk* chunk);
	void criSjUni_PutChunk(CriSjObject* object, int lane, CriSjChunk* chunk);
	void criSjUni_UngetChunk(CriSjObject* object, int lane, CriSjChunk* chunk);
	int criSjUni_GetTotalSize(CriSjObject* object, int lane);
	void criSjUni_enterCs(CriSjObject* sj);
	void criSjUni_leaveCs(CriSjObject* sj);

	// cri_sjuni_criheap.cpp
	CriSjUni* criSj_CreateUniversal(_criheap_struct* heap, int split, int chains);
	void criSj_DestroyByHeap(CriSjObject* sj);
	CriSjUni* criSj_CreateUniversalWithConfig(_criheap_struct* heap, int split, int chains, const CriSjHeapConfig* config);
	CriSjUni* criSjUni_CreateByHeap(const CriSjUniConfig* config, _criheap_struct* heap, int kind);
	CriSjRbf* criSj_CreateRingBufferWithConfig(_criheap_struct* heap, int size, int extra, int align, const char* name, const CriSjHeapConfig* config);
	CriSjRbf* criSjRbf_CreateByHeap(const CriSjRbfConfig* config, _criheap_struct* heap, int kind);

	// cri_thread.cpp
	CRITICAL_SECTION* CRICRS_Create(void* work, unsigned int size);
	void CRICRS_Destroy(CRITICAL_SECTION* cs);
	int CRICRS_Enter(CRITICAL_SECTION* cs);
	int CRICRS_Leave(CRITICAL_SECTION* cs);
	void CRIERR_CallErr(const char* message);
	void SJERR_CallErr(const char* message);

	// cri_usfcmn.cpp
	unsigned char* criUsfCmn_GetContents(unsigned char* data, unsigned int len, int* size);
	int criUtf_GetHeader(const unsigned char* data, CriUtfHeader* header);
	int criUtf_GetIffHeader(const unsigned char* data, unsigned int* header);

	// cri_usfdmx.cpp
	CriUsfDmx* criUsfDmx_Create(_criheap_struct* heap, int outputs);
	void criUsfDmx_Destroy(CriUsfDmx* dmx);
	void criUsfDmx_Execute(CriUsfDmx* dmx);
	int criUsfDmx_GetStatus(const CriUsfDmx* dmx);
	void criUsfDmx_SetInputEnd(CriUsfDmx* dmx);
	void criUsfDmx_SetInputSj(CriUsfDmx* dmx, CriSjObject* sj);
	void criUsfDmx_SetOutputSj(CriUsfDmx* dmx, int index, CriSjObject* sj, unsigned int id, int channel);
	void criUsfDmx_SetThrououtSwitch(CriUsfDmx* dmx, char on);
	void criUsfDmx_Start(CriUsfDmx* dmx);
	void criUsfDmx_Stop(CriUsfDmx* dmx);

	// cri_utfcmn.cpp
	unsigned short criUtfRtv_GetNumFields(const unsigned char* data, unsigned int size);
	int criUtf_GetTypeSize(int type);

	// cri_utfrtv.cpp
	int criUtfRtv_ConvFieldNameToNo(const CriUtfRtv* utf, const char* name);
	int criUtfRtv_GetData(const CriUtfRtv* utf, unsigned int record, int number, CriUtfValue* value);
	unsigned int criUtfRtv_GetDataUint32Fn(const CriUtfRtv* utf, unsigned int record, const char* name);
	unsigned __int64 criUtfRtv_GetDataUint64(const CriUtfRtv* utf, unsigned int record, int number);
	int criUtfRtv_GetField(const CriUtfRtv* utf, const unsigned char* data, CriUtfField* field);
	int criUtfRtv_GetNumRecord(const CriUtfRtv* utf);

	// cri_utfrtv_index.cpp
	void criUtfRtv_DeleteIndexTableForFastSearch(CriUtfRtv* utf, unsigned int table);

	// cri_utfrtv_obj.cpp
	CriUtfRtv* criUtfRtv_SetupMembers(CriUtfRtv* utf, void* allocation, unsigned int, CriUtfField* fields, void* tableAllocation, const unsigned char* data,
		unsigned int size, const CriUtfHeap* heap, int type);

	// cri_utfrtv_obj_criheap.cpp
	CriUtfRtv* criUtfRtv_Create(_criheap_struct* heap, const void* data, unsigned int size);
	CriUtfRtv* criUtfRtv_CreateWithHeapType(_criheap_struct* heap, int type, const void* data, unsigned int size);

	// cri_utfrtv_obj_heap.cpp
	void* criUtfHeap_Alloc(const CriUtfHeap* heap, unsigned int size, const char* name, int align, int type);
	void criUtfHeap_Free(const CriUtfHeap* heap, void* memory);
	CriUtfRtv* criUtfRtv_CreateByUtfHeapWithHeapType(const CriUtfHeap* heap, int type, const void* data, unsigned int size);
	void criUtfRtv_Destroy(CriUtfRtv* utf);

	// crimvply_amng.cpp
	CriMvPlyAmngObj* criMvPlyAmng_Create(CriMvPlayer* player, _criheap_struct* heap, const CriMvStreamingParameters* params);
	int criMvPlyAmng_CreateAudioDecoder(CriMvPlyAmngObj* amng, CriMvPlayer* player, _criheap_struct* heap, const CriMvAudioHeader* track, int number, int slot);
	void criMvPlyAmng_Destroy(CriMvPlyAmngObj* amng, _criheap_struct* heap);
	void criMvPlyAmng_DestroyAudioDecoder(CriMvPlyAmngObj* amng, _criheap_struct* heap, int track);
	void criMvPlyAmng_ExecuteAudioServer(CriMvPlyAmngObj* amng, CriMvPlayer* player);
	unsigned int criMvPlyAmng_GetDataSizeWave(CriMvPlyAmngObj* amng, int track, CriMvPlayer* player, unsigned int channels);
	unsigned int criMvPlyAmng_GetWaveFloat(CriMvPlyAmngObj* amng, int track, CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples,
		CriMvPlyWaveInfo* info);
	unsigned int criMvPlyAmng_GetWaveInt16(CriMvPlyAmngObj* amng, int track, CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples,
		CriMvPlyWaveInfo* info);
	int criMvPlyAmng_IsEnd(CriMvPlyAmngObj* amng, CriMvPlayer* player);
	int criMvPlyAmng_IsEndTrack(CriMvPlyAmngObj* amng, CriMvPlayer* player, int track);
	void criMvPlyAmng_Finalize();
	void criMvPlyAmng_Initialize();
	int criMvPlyAmng_IsReady(CriMvPlyAmngObj* amng, CriMvPlayer* player);
	void criMvPlyAmng_Pause(CriMvPlyAmngObj* amng);
	void criMvPlyAmng_ResetAudioSj(CriMvPlyAmngObj* amng);
	void criMvPlyAmng_Stop(CriMvPlyAmngObj* amng);
	void criAlphaDec_DetachDecModule();
	CriVmpv* crimvply_AlphaCreate(_criheap_struct* heap, int width, int height, int frames, void* buffer, int size, int extra);
	int crimvply_AlphaDecodeFrame(CriVmpv* alpha);
	void crimvply_AlphaDestroy(CriVmpv* alpha);
	void crimvply_AlphaExecute(CriVmpv* alpha);
	void crimvply_AlphaFinalize();
	unsigned int crimvply_AlphaGetFramePointer(CriVmpv* alpha, CriMvAlphaFrameInfo* info);
	CriSjObject* crimvply_AlphaGetInputSj(CriVmpv* alpha);
	unsigned int crimvply_AlphaGetNextFrameInfo(CriVmpv* alpha, CriMvAlphaFrameInfo* info);
	int crimvply_AlphaGetNumDecPool(CriVmpv* alpha);
	int crimvply_AlphaGetStatus(CriVmpv* alpha);
	void crimvply_AlphaInitialize();
	void crimvply_AlphaReleaseFramePointer(CriVmpv* alpha, const CriMvAlphaFrameInfo* frame);
	void crimvply_AlphaRequestStop(CriVmpv* alpha);
	void crimvply_AlphaStart(CriVmpv* alpha);
	void crimvply_AlphaTerminateSupply(CriVmpv* alpha);
	void crimvply_InitAlpha();
	void crimvply_amng_SetHeaderCallback(CriMvPlyAmngObj* amng, CriMvPlyAmngHeaderCallback callback, CriMvPlayer* player);
	void mvPlyAdec_StartAudioDecoder(CriMvPlyAmngObj* amng, CriMvPlayer* player);

	// crimvply_lib.cpp
	void criMvPly_CalcSeekPosition(CriMvPlayer* player, const void* data, int len, int frame, unsigned __int64* offset, int* found);
	CriMvPlayer* criMvPly_Create(_criheap_struct* heap);
	void criMvPly_Destroy(CriMvPlayer* player);
	void criMvPly_Execute(CriMvPlayer* player);
	int criMvPly_GetFrameARGB8888(CriMvPlayer* player, unsigned char* buffer, unsigned int pitch, unsigned int, CriMvPlayerFrameInfo* info);
	unsigned int criMvPly_GetNextFrameInfo(CriMvPlayer* player, CriMvPlayerFrameInfo* info);
	int criMvPly_GetStatus(const CriMvPlayer* player);
	void criMvPly_GetStreamingParameters(CriMvPlayer* player, CriMvStreamingParameters* out);
	void criMvPly_Initialize();
	void criMvPly_PutInputChunk(CriMvPlayer* player, const CriSjChunk* chunk, int used);
	void criMvPly_SetDemuxOutputSj(CriMvPlayer* player, CriSjObject* sj, unsigned int stream, unsigned int channel);
	unsigned int crimvply_AllocateWorkBufferLocked(CriMvPlayer* player, _criheap_struct* heap, const CriMvStreamingParameters* params);
	unsigned int crimvply_AudioCall0A(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info);
	unsigned int crimvply_AudioCall0B(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info);
	unsigned int crimvply_AudioCall1A(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info);
	unsigned int crimvply_AudioCall1B(CriMvPlayer* player, unsigned int channels, void** buffers, unsigned int samples, CriMvPlyWaveInfo* info);
	unsigned int crimvply_AudioSet0(CriMvPlayer* player, unsigned int channels);
	unsigned int crimvply_AudioSet1(CriMvPlayer* player, unsigned int channels);
	int crimvply_AudioReset0(CriMvPlayer* player);
	int crimvply_AudioReset1(CriMvPlayer* player);
	int criMvPly_AttachSubAudio(CriMvPlayer* player, _criheap_struct* heap, int track);
	void criMvPly_DetachSubAudio(CriMvPlayer* player);
	int crimvply_GetDecodedFrames(CriMvPlayer* player);
	void crimvply_GetInputChunk(CriMvPlayer* player, CriSjChunk* chunk);
	void crimvply_IncrementStateLocked(CriMvPlayer* player);
	void crimvply_ReleaseResourcesInCs(CriMvPlayer* player);
	void crimvply_RequestStopInCs(CriMvPlayer* player);
	void crimvply_SetAudioMode(CriMvPlayer* player, int on);
	void crimvply_SetDecodeOption(CriMvPlayer* player, unsigned int option);
	void crimvply_SetDecodeRange(CriMvPlayer* player, unsigned int from, unsigned int to);
	void crimvply_SetStopFlags(CriMvPlayer* player);
	void criMvPly_SetSoundOutputBufferSamples(CriMvPlayer* player, unsigned int value);
	void criMvPly_SetAudioTrack(CriMvPlayer* player, unsigned int value);
	void crimvply_StartLocked(CriMvPlayer* player);
	void crimvply_UpdatePlaying(CriMvPlayer* player);
	void crimvply_occurUserError(CriMvPlayer* player, const char* message, unsigned int code);
	void crimvply_transitErrorState(CriMvPlayer* player, const char* message);

	// crivdec.cpp
	void criMvPly_Finalize();
	void criUsfDmx_Initialize();
	CriVmpv* criVdec_Create(_criheap_struct* heap, int width, int height, int frames, void* buffer, int size, int extra);
	int criVdec_DecodeFrame(CriVmpv* vmpv);
	void criVdec_Destroy(CriVmpv* vmpv);
	void criVdec_Execute(CriVmpv* vmpv);
	void criVdec_Finalize();
	unsigned int criVdec_GetFramePointer(CriVmpv* vmpv, CriMvFrameInfo* info);
	CriSjObject* criVdec_GetInputSj(CriVmpv* vmpv);
	unsigned int criVdec_GetNextFrameInfo(CriVmpv* vmpv, CriMvFrameInfo* info);
	int criVdec_GetNumDecPool(CriVmpv* vmpv);
	int criVdec_GetNumPictureData(CriVmpv* vmpv);
	void criVdec_GetOffsetConcatenated(CriVmpv* vmpv, int picture, unsigned long long* time, unsigned long long* rate);
	int criVdec_GetStatus(CriVmpv* vmpv);
	void criVdec_Initialize();
	void criVdec_ReleaseFramePointer(CriVmpv* vmpv, const CriMvFrameInfo* frame);
	void criVdec_RequestStop(CriVmpv* vmpv);
	void criVdec_SetFramerate(CriVmpv* vmpv, int framerate);
	void criVdec_Start(CriVmpv* vmpv);
	void criVdec_TerminateSupply(CriVmpv* vmpv);
	void criVdec_SetInterface(const CriVdecInterface* vdecInterface);
	const CriVdecAlphaInterface* criVmpv_GetAlphaInterface();
	const CriVdecInterface* criVmpv_GetInterface();

	// crivmpv_lib.cpp
	const unsigned char* MPV_SearchDelim(const unsigned char* data, int len, int mask);
	CriVmpv* criVmpv_Create(_criheap_struct* heap, int width, int height, int frames, void* buffer, int size, int extra);
	int criVmpv_DecodeStep(CriVmpv* vmpv);
	void criVmpv_Destroy(CriVmpv* vmpv);
	void criVmpv_Finalize();
	int criVmpv_GetFramePointer(CriVmpv* vmpv, const CriMvPlane* planes, CriMvFrameInfo* info);
	CriSjObject* criVmpv_GetInputSj(CriVmpv* vmpv);
	int criVmpv_GetNumDecPool(CriVmpv* vmpv);
	int criVmpv_GetNumPictureData(CriVmpv* vmpv);
	int criVmpv_GetStatus(CriVmpv* vmpv);
	void criVmpv_GetVideoParameter(CriVmpv* vmpv, CrivmpvVideoParameters* parameters);
	void criVmpv_Initialize();
	void criVmpv_ReleaseAlphaFramePointer(CriVmpv* vmpv, const CriMvAlphaFrameInfo* frame);
	void criVmpv_SetFramerate(CriVmpv* vmpv, int framerate);
	void criVmpv_SkipFrame(CriVmpv* vmpv);
	void criVmpv_TerminateSupply(CriVmpv* vmpv);
	unsigned int crivmpv_CopyFrame(CriVmpv* vmpv, const CriMvPlane* target, CriMvAlphaFrameInfo* info);
	void crivmpv_Execute(CriVmpv* vmpv);
	void crivmpv_GetConcatTime(CriVmpv* vmpv, int picture, unsigned long long* time, unsigned long long* rate);
	void crivmpv_GetFramePoolSizes(CriVmpv* vmpv, int* numPictures, int* lane1, int* lane3, int* lane2, int* lane0);
	unsigned int crivmpv_HoldFrame(CriVmpv* vmpv, CriMvFrameInfo* info);
	unsigned int crivmpv_HoldFrameYuv(CriVmpv* vmpv, CriMvAlphaFrameInfo* info);
	unsigned int crivmpv_PeekFrame(CriVmpv* vmpv, CriMvFrameInfo* info);
	void crivmpv_ReleaseHeldFrame(CriVmpv* vmpv, const CriMvFrameInfo* frame);
	void crivmpv_RequestStop(CriVmpv* vmpv);
	void crivmpv_Reset(CriVmpv* vmpv);
	void crivmpv_SetDecodeThreads(CriVmpv* vmpv, unsigned int mask);
	void crivmpv_SetFrameOffset(CriVmpv* vmpv, int offset, int count);
	void crivmpv_SetPictureCallback(CriVmpv* vmpv, CrivmpvSequenceFn callback, CriMvPlayer* player);
	void crivmpv_occurUserError(void* object, const char* message, unsigned int code);
	unsigned int discardInvalidHoldPool(CriVmpv* vmpv, CriMvAlphaFrameInfo* info);

	// mpv_deli.cpp
	void mpvdeli_CheckStartCodeTable();

	// mpv_err.cpp
	void MPVERR_Init();
	int MPVERR_SetCode(MpvDecoder* dec, int code);
	int MPV_SetErrFunc(MpvDecoder* dec, MpvErrorFn callback, void* object);
	void mpverr_InitRecord(MpvErrorRecord* record);

	// mpv_hdec.cpp
	int MPVHDEC_RecoverSj(MpvDecoder* dec, unsigned int mask, SJ sj);
	int MPV_DecodePicAtrSj(MpvDecoder* dec, SJ sj);
	void MPV_GetPicUsr(const MpvDecoder* dec, void** usr, int* size);
	unsigned int MPV_GoGetNextDelimSj(SJ sj, unsigned int* code);
	unsigned int MPV_GoNextDelimSj(SJ sj);
	int MPV_MoveChunk(SJ sj, int lane, int bytes);
	int MPV_MoveChunk2(SJ sj, int lane, int bytes);
	void MPV_RequestAbort(MpvDecoder* dec);
	void mpvmulti_ConcealTaskGap(int last, MpvDecoder* target, const MpvMulti* list);

	// mpv_lib.cpp
	int MPVLIB_CheckHn(MpvDecoder* dec);
	void MPVLIB_InitDctPaSelfReferential(MpvDecoder* dec);
	void MPVLIB_InitObjSelfReferential(MpvDecoder* dec);
	MpvDecoder* MPV_Create();
	int MPV_Destroy(MpvDecoder* dec);
	void MPV_Finish();
	int MPV_Init(int count, char* work);
	int MPV_SetCond(MpvDecoder* dec, int condition, int value);
	void MPV_SetPicUsrBuffer(MpvDecoder* dec, void* buffer, int size);

	// mpv_m2v.cpp
	void DCT_Isse2Init();
	void DCT_IsseInit();
	int MPVM2V_DecodePicAtr(MpvDecoder* dec, SJ sj);
	void mpvidct_TransformXmm(const short* coefficients, short* out, int hasAc);
	void mpvm2v_Call08(void* m2v, int condition, int value);
	void mpvm2v_Call1C(void* m2v);
	void* mpvm2v_Create(MpvDecoder* dec);
	int mpvm2v_DecodeFrame(MpvDecoder* dec, SJ sj, MpvFrame* frame);
	void mpvm2v_Finish();
	void mpvm2v_Init();
	void mpvm2v_Reset(MpvDecoder* dec);

	// mpv_mc.cpp
	void MPVUMC_EndOfFrame(MpvDecoder* dec);
	void MPVUMC_Finish();
	void mpvmc_SelectIdct();
	void mpvmc_SelectMc();

	// mpv_multi.cpp
	MpvMulti* MPVMULTI_Create();
	int MPVMULTI_DecPicture(MpvMulti* multi, SJ sj, MpvFrame*, MpvMultiInfo* info);
	void MPVMULTI_Destroy(MpvMulti* multi);
	void MPVMULTI_Finish();
	void MPVMULTI_Init();
	void MPVMULTI_RequestStop(MpvMulti* multi);
	void MPVMULTI_SetAffinity(MpvMulti* multi, unsigned int mask);

	// mpv_slice.cpp
	int MPVSL_DecPicture(MpvDecoder* dec, SJ sj);
	void MPVSL_Destroy(MpvDecoder* dec);
	void mpvsl_DecodeBPictureMacroblocks(MpvDecoder* dec, SJ sj);
	void mpvsl_DecodeDPictureMacroblocks(MpvDecoder* dec, SJ sj);
	void mpvsl_DecodeIPictureMacroblocks(MpvDecoder* dec, SJ sj);
	void mpvsl_DecodePredictedMacroblocks(MpvDecoder* dec, SJ sj);

	// mpv_small.cpp
	void MPVCDEC_Init(void* work);
	int MPVDEC_CheckVersion(const char* version, int size, int align);
	void MPVM2V_Destroy(MpvDecoder* dec);
	void MPVM2V_SetCond(MpvDecoder* dec, int condition, int value);
	int MPV_CheckDelim(const unsigned char* data);
	int MPV_DecodeFrmSj(MpvDecoder* dec, SJ sj, MpvFrame* frame);
	int MPV_DecodePicAtr(MpvDecoder* dec, const SJCK* data, int* used);
	int MPV_GetPicAtr(MpvDecoder* dec, MpvPicAtr* atr);
	void UTY_MemcpyDword(void* target, const void* source, unsigned int words);
	void MEM_Copy(void* target, const void* source, unsigned int size);
	void UTY_MemsetDword(void* target, unsigned int value, unsigned int words);
	void mpvcdec_dct_isse_transthumbnail(const short* coefficients, short* pel, int count);

	// mpv_support.cpp
	void MPVCONCEAL_Finish(MpvDecoder* dec);
	void MPVFRM_Init();
	char* MPVLIB_ConvWorkAddr(char* work);
	void M2VCONCEAL_GetMbaInfo(const MpvM2v* decoder, int* first, int* last);
	void M2VCONCEAL_StartTask(MpvM2v* decoder);
	void M2VMC_MacroBlock(MpvM2v* m2v);
	void M2VMC_Skipped(MpvM2v* m2v, int previous);
	void MPVBDEC_Init(MpvSharedWork* shared);
	void MPVCMC_InitObj(MpvDecoder* dec);
	char* criStr_Append(char* destination, unsigned int size, const char* source);
	char* criStr_Copy(char* destination, unsigned int size, const char* source);
	char* criStr_CopyN(char* destination, unsigned int size, const char* source, unsigned int count);
	void mpvbdec_InitTables();
	void mpvcdec_InitDct(void* work);
	void mpvcdec_InitFuncsIdct();
	void mpvcdec_SetDctFunc(MpvDecoder* dec, int mode);
	void mpvdec_EndRowRange(MpvM2v* decoder);
	void mpvidct_TransformSse2(const short* coefficients, short* out, int hasAc);
	void mpvlib_BeginPicture(MpvDecoder* handle);
	void mpvlib_CreateMultiDecoder(MpvDecoder* handle);
	void mpvlib_EndRowRange(MpvDecoder* handle);
	void mpvlib_GetRowRange(const MpvDecoder* handle, int* first, int* last);
	void mpvlib_OutputBackwardDcMb(MpvDecoder* dec);
	void mpvlib_OutputBiDcMb(MpvDecoder* dec);
	void mpvlib_OutputForwardDcMb(MpvDecoder* dec);
	void mpvlib_RedoMacroblocks(MpvDecoder* handle, int count);
	void mpvlib_ResetPictureCount(MpvDecoder* handle);
	void mpvlib_ResetRowRange(MpvDecoder* handle);
	void mpvlib_ResetTables();
	void mpvlib_SkipMacroblocks(MpvDecoder* handle, int count);
	void mpvlib_TransformCodedBlocks(MpvSliceState* slice);
	void mpvsl_ClearState(MpvSliceState* table);

	// mpv_vlc.cpp
	void MPVVLC_Init(MpvVlcWorkCopy* work, MpvSharedWork* shared);

	// sj_crs.cpp
	void SJCRS_Finish();
	void SJCRS_Init();
	void SJCRS_Lock();
	void SJCRS_Unlock();
	void SJ_SplitChunk(const SJCK* chunk, int len, SJCK* first, SJCK* rest);

	// sj_mem.cpp
	SjMem* SJMEM_Create(void* data, int size);
	void SJMEM_Finish();
	void SJMEM_Init();

	// sj_rbf.cpp
	SjRbf* SJRBF_Create(void* buffer, int size, int extra);
	void SJRBF_Finish();
	void SJRBF_Init();
	void sjrbf_Error(const char* code, const char* detail);

	// sj_uni.cpp
	void SJUNI_Finish();
	void SJUNI_Init();

	// Generated/SmallHelpers.cpp
	void mpvbdec_InitTables2();
}
