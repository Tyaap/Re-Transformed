#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/crimv_common.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriError/CriError.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvPly/CriMvPlayer.h"
#include "CriMvEasyFileReaderMem.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/crimveasy_player.h"
#include "ExternalLibraries/cri/dev_libs/CriMovie/src/CriMvEasy/CriMvFileReaderInterface.h"
#include <string.h>
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriMpvDecoder.h"

// Every name not from the matched symbols is a descriptive
// guess, as are all the parameter lists of the unnamed functions.
//
// The members (the object is 0x560 bytes; its 8-byte alignment puts the first member at +0x8):
//   +0x008 the CRI movie player handle      +0x00C the heap
//   +0x010 the streaming parameters are the caller's (+0x014, 0x280 bytes; +0x060 the audio
//          track played, the tracks +0x064.. 16 bytes each: rate, channels, ..)
//   +0x2D8 the file reader in use, +0x3D8 the caller's, +0x3DC the memory reader
//   +0x2DC the sound output, +0x50C the sub-audio output, +0x2E0 the system timer
//   +0x310 the time / +0x318 its unit, +0x320 the read position, +0x328 the file size
//   +0x3EC the file name (0x100 bytes), +0x518 / +0x51C the data-request callback,
//   +0x538 / +0x53C the cue-point callback, +0x554 the modules are stopped, +0x558 an error

extern "C"
{
	int criMvEasyPlayer_CompareFrameTime(CriMvEasyPlayer* self, const CriMvPlayerFrameInfo* frame, unsigned __int64 time, unsigned __int64 timeUnit, void* user);

	const char* g_crimveasy_VersionString;                          // 0x00C57EB8
	unsigned int g_crimveasy_PlayerCount;                           // 0x00C57E58
}

#define ERR(e) ((e).m_code)

namespace
{
	const double kFrameTime = 0.033366698771715164;                        // 0x00A5B618
}

// the function asked whether a frame is due (+0x520), and its argument (+0x524)
void CriMvEasyPlayer::SetCompareFrameTimeCallback(CriMvCompareFrameTimeCallback callback, void* user, CriError& err)   // (an out-of-line call in the original)
{
	err.m_code = 0;
	cbfunc_compare_ftime = callback;
	usrobj_compare_ftime = user;
}

extern "C"
{
	// The plain frame time comparison: whether the frame's time in milliseconds has been reached
	// by the time count / unit. (Used when no compare callback is set; has the callback's shape.)
	int __stdcall crimveasy_IsFrameTimeReached(CriMvEasyPlayer* player, CriMvPlayerFrameInfo* frame,
		unsigned __int64 count, unsigned __int64 unit, void* user)
	{
		const float frameTime = static_cast<float>(static_cast<double>(frame->m_time) * 1000.0
			/ static_cast<double>(frame->m_timeUnit));
		const float time = static_cast<float>(static_cast<double>(count) * 1000.0
			/ static_cast<double>(unit));
		return frameTime <= time ? 1 : 0;
	}
}

// The default frame timing: is it time to show the frame? Whole stretches of ten minutes (less
// one) common to both times go first, so that the milliseconds fit a float. No timer: always. The
// comparison holds its answer through the fluctuation allowed about the frame's time: mode 2
// (showing) until the frame is well ahead, mode 1 (waiting) until it is due, 0 not yet decided.
int criMvEasyPlayer_CompareFrameTime(CriMvEasyPlayer* self, const CriMvPlayerFrameInfo* frame, unsigned __int64 time, unsigned __int64 timeUnit, void*)
{
	int result = 0;
	if (self->timertype == 0)
	{
		return 1;
	}
	const float accuracy = self->timertype == 1 ? self->accuracy_system_tmr_msec : self->accuracy_audio_tmr_msec;
	float fluctuation = self->fluctuation_adjust * self->fluctuation_system;
	const float upper = accuracy + fluctuation;
	const unsigned __int64 frameUnit = frame->m_timeUnit;
	unsigned __int64 frameTime = frame->m_time;
	const unsigned __int64 frameStretches = frameTime / (frameUnit * 600);
	const unsigned __int64 timeStretches = time / (timeUnit * 600);
	if (frameStretches >= 2 && timeStretches >= 2)
	{
		const unsigned __int64 common = (timeStretches < frameStretches ? timeStretches : frameStretches) - 1;
		frameTime -= common * frameUnit * 600;
		time -= common * timeUnit * 600;
	}
	const float frameMsec = static_cast<float>(static_cast<double>(frameTime) * 1000.0 / static_cast<double>(frameUnit));
	const float timeMsec = static_cast<float>(static_cast<double>(time) * 1000.0 / static_cast<double>(timeUnit));
	float difference = timeMsec - frameMsec;
	switch (self->compare_mode)
	{
	case 1:
	{
		const float due = timeMsec - fluctuation - frameMsec;
		if (0.0f <= due)
		{
			result = 1;
			if (due < fluctuation)
			{
				self->compare_mode = 2;
				return 1;
			}
		}
		return result;
	}
	case 2:
		difference = upper + timeMsec - frameMsec;
		if (0.0f <= difference)
		{
			return 1;
		}
		fluctuation = -fluctuation;
		break;
	default:
		if (0.0f <= difference)
		{
			if (upper <= difference)
			{
				return 1;
			}
			self->compare_mode = 2;
			return 1;
		}
		break;
	}
	if (fluctuation < difference)
	{
		self->compare_mode = 1;
		return result;
	}
	return result;
}

// whether the next frame's time has come (asks the compare callback when one is set)
int CriMvEasyPlayer::IsNextFrameOnTime(CriError& err)
{
	err.m_code = 0;
	if (pause_flag == 1 || req_start_modules == 1 || static_cast<unsigned int>(criMvPly_GetStatus(mvply)) <= 4)
	{
		return 0;
	}
	CriMvPlayerFrameInfo frame;
	if (criMvPly_GetNextFrameInfo(mvply, &frame) == 0)
	{
		return 0;
	}
	unsigned __int64 count;
	unsigned __int64 unit;
	GetTime(count, unit, err);
	if (cbfunc_compare_ftime != 0)
	{
		return cbfunc_compare_ftime(this, &frame, count, unit, usrobj_compare_ftime);
	}
	return crimveasy_IsFrameTimeReached(this, &frame, count, unit, usrobj_compare_ftime);
}

// the frame that is due, converted into the image
int CriMvEasyPlayer::GetFrameOnTimeAsARGB32(unsigned char* image, unsigned int pitch, unsigned int size, CriMvPlayerFrameInfo* frame, CriError& err)
{
	err.m_code = 0;
	if (IsNextFrameOnTime(err) != 1)
	{
		return 0;
	}
	return criMvPly_GetFrameARGB8888(mvply, image, pitch, size, frame);
}

// The handle's per-playback state back to the start: no header decode, prepare or module start
// requested, no reinput, no file change; the next data counts as ready when it comes from a file
// input and no request callback supplies it; no audio tracks; the timers' times 0 in unit 1.
void CriMvEasyPlayer::resetHandleParameters()
{
	req_decode_header_flag = 0;
	req_prepare_flag = 0;
	req_start_modules = 0;
	reinput_cnt = 0;
	change_file_mode = 0;
	if (cbfunc_file_request != 0)
	{
		is_ready_next_data = 0;
	}
	else if (input_src != 0 && input_mode != 0)
	{
		is_ready_next_data = 1;
	}
	num_track_audio_data = 0;
	num_track_audio_out = 0;
	time_syslog_count = 0;
	time_syslog_unit = 1;
	time_ofs_count = 0;
	time_ofs_unit = 1;
	time_prev_audio_count = 0;
	time_prev_audio_unit = 1;
}

// the memory reader and the CRI player go, then this object
void CriMvEasyPlayer::Destroy(CriError& err)
{
	err.m_code = 0;
	if (mem_reader != 0)
	{
		mem_reader->Destroy();
		mem_reader = 0;
	}
	CriMvPlayer* const player = mvply;
	mvply = 0;
	criMvPly_Destroy(player);
	heap = 0;
	--g_crimveasy_PlayerCount;
	delete this;
}

// the movie player's status as the easy player's: preparing (1), ready (3), playing (4, 5),
// ended (6); stopping keeps the status before it (+0x2E8); an error (+0x558) is 7
int CriMvEasyPlayer::GetStatus(CriError& err)
{
	ERR(err) = 0;
	const int status = criMvPly_GetStatus(mvply);
	if (error_flag == 1)
	{
		return MVEASY_STATUS_ERROR;
	}
	switch (status)
	{
	case CRIMVPLY_STATUS_DECHDR:
	case CRIMVPLY_STATUS_WAIT_PREP:
		return MVEASY_STATUS_DECHDR;
	case CRIMVPLY_STATUS_PREP:
		return MVEASY_STATUS_PREP;
	case CRIMVPLY_STATUS_WAIT_PLAYING:
		return MVEASY_STATUS_READY;
	case CRIMVPLY_STATUS_PLAYING:
	case CRIMVPLY_STATUS_WAIT_PLAYEND:
		return MVEASY_STATUS_PLAYING;
	case CRIMVPLY_STATUS_PLAYEND:
		return MVEASY_STATUS_PLAYEND;
	case CRIMVPLY_STATUS_STOP_PROCESSING:
	case CRIMVPLY_STATUS_WAIT_STOP:
	case CRIMVPLY_STATUS_ERROR:
		return pre_ezstat;
	default:
		return MVEASY_STATUS_STOP;
	}
}

// the samples the main audio can give now: those of its track, at most those of the center
// voice (+0x508) while both are playing
unsigned int crimveasy_GetPlayableSamples(CriMvEasyPlayer* self)
{
	const int idle = crimvply_AudioReset0(self->mvply);
	const unsigned int main = crimvply_AudioSet0(self->mvply, self->num_track_audio_data);
	unsigned int samples = main;
	if (self->voice_attached_track != -1)
	{
		const int centerIdle = crimvply_AudioReset1(self->mvply);
		samples = crimvply_AudioSet1(self->mvply, 1);
		if (idle != 1 && (centerIdle == 1 || main <= samples))
		{
			samples = main;
		}
	}
	return samples;
}

// the main audio's 16-bit samples into the sound output's buffers (silence when the audio is
// idle); the center voice into its channel, or silence there
int crimveasy_FillMainInt16(CriMvEasyPlayer* self, unsigned int channels, void** buffers, unsigned int samples)
{
	int result = 0;
	int centerIdle = 1;
	if (self == 0 || self->sndout == 0 || self->stmprm.track_play_audio == -1)
	{
		return 0;
	}
	const int status = criMvPly_GetStatus(self->mvply);
	if (status == CRIMVPLY_STATUS_STOP || status == CRIMVPLY_STATUS_DECHDR || status == CRIMVPLY_STATUS_WAIT_PREP)
	{
		return 0;
	}
	// the output buffers less the center channel (+0x500) when the track's channels are not the output's
	void* out[8];
	for (unsigned int i = 0; i < 8; ++i)
	{
		out[i] = 0;
	}
	for (unsigned int i = 0; i < channels; ++i)
	{
		unsigned int from = i;
		if (self->num_track_audio_data != self->num_track_audio_out && self->center_ch <= i && i + 1 < channels)
		{
			from = i + 1;
		}
		out[i] = buffers[from];
	}
	void* center = buffers[self->center_ch];
	CriMvPlayer* const player = self->mvply;
	const int idle = crimvply_AudioReset0(player);
	if (self->voice_attached_track != -1)
	{
		centerIdle = crimvply_AudioReset1(player);
	}
	const unsigned int playable = crimveasy_GetPlayableSamples(self);
	if (playable == 0)
	{
		return 0;
	}
	const unsigned int count = playable < samples ? playable : samples;
	CriMvPlyWaveInfo info;
	if (idle == 0)
	{
		result = crimvply_AudioCall0A(self->mvply, self->num_track_audio_data, out, count, &info);
	}
	else
	{
		for (unsigned int i = 0; i < 8; ++i)
		{
			if (out[i] != 0)
			{
				memset(out[i], 0, count * 2);
			}
		}
	}
	unsigned int size;
	if (self->voice_attached_track == -1)
	{
		if (self->num_track_audio_data == self->num_track_audio_out)
		{
			return result;
		}
		size = count * 2;
	}
	else
	{
		if (centerIdle == 0)
		{
			return crimvply_AudioCall1A(self->mvply, 1, &center, count, &info);
		}
		size = count * 4;
	}
	memset(center, 0, size);
	return result;
}

// as crimveasy_FillMainInt16, the samples as floats
int crimveasy_FillMainFloat(CriMvEasyPlayer* self, unsigned int channels, void** buffers, unsigned int samples)
{
	int result = 0;
	int centerIdle = 1;
	if (self == 0 || self->sndout == 0 || self->stmprm.track_play_audio == -1)
	{
		return 0;
	}
	const int status = criMvPly_GetStatus(self->mvply);
	if (status == CRIMVPLY_STATUS_STOP || status == CRIMVPLY_STATUS_DECHDR || status == CRIMVPLY_STATUS_WAIT_PREP)
	{
		return 0;
	}
	// the output buffers less the center channel (+0x500) when the track's channels are not the output's
	void* out[8];
	for (unsigned int i = 0; i < 8; ++i)
	{
		out[i] = 0;
	}
	for (unsigned int i = 0; i < channels; ++i)
	{
		unsigned int from = i;
		if (self->num_track_audio_data != self->num_track_audio_out && self->center_ch <= i && i + 1 < channels)
		{
			from = i + 1;
		}
		out[i] = buffers[from];
	}
	void* center = buffers[self->center_ch];
	CriMvPlayer* const player = self->mvply;
	const int idle = crimvply_AudioReset0(player);
	if (self->voice_attached_track != -1)
	{
		centerIdle = crimvply_AudioReset1(player);
	}
	const unsigned int playable = crimveasy_GetPlayableSamples(self);
	if (playable == 0)
	{
		return 0;
	}
	const unsigned int count = playable < samples ? playable : samples;
	CriMvPlyWaveInfo info;
	if (idle == 0)
	{
		result = crimvply_AudioCall0B(self->mvply, self->num_track_audio_data, out, count, &info);
	}
	else
	{
		for (unsigned int i = 0; i < 8; ++i)
		{
			if (out[i] != 0)
			{
				memset(out[i], 0, count * 4);
			}
		}
	}
	if (self->voice_attached_track == -1)
	{
		if (self->num_track_audio_data == self->num_track_audio_out)
		{
			return result;
		}
	}
	else if (centerIdle == 0)
	{
		return crimvply_AudioCall1B(self->mvply, 1, &center, count, &info);
	}
	memset(center, 0, count * 4);
	return result;
}

// the sub audio's (+0x514) float samples into the sub-audio output's buffers
int crimveasy_FillSubFloat(CriMvEasyPlayer* self, unsigned int channels, void** buffers, unsigned int samples)
{
	if (self != 0 && self->if_subaudio != 0 && self->attached_subaudio_track != -1)
	{
		const int status = criMvPly_GetStatus(self->mvply);
		if (status != CRIMVPLY_STATUS_STOP && status != CRIMVPLY_STATUS_DECHDR && status != CRIMVPLY_STATUS_WAIT_PREP)
		{
			void* out[8];
			for (unsigned int i = 0; i < channels; ++i)
			{
				out[i] = buffers[i];
			}
			const unsigned int playable = crimvply_AudioSet1(self->mvply, self->stmprm.audio_prm[self->attached_subaudio_track].m_channels);
			if (playable < samples)
			{
				samples = playable;
			}
			if (samples != 0)
			{
				CriMvPlyWaveInfo info;
				return crimvply_AudioCall1B(self->mvply, self->stmprm.audio_prm[self->attached_subaudio_track].m_channels, out, samples, &info);
			}
		}
	}
	return 0;
}

// as crimveasy_FillSubFloat, 16-bit (it checks the main output, as the original does)
int crimveasy_FillSubInt16(CriMvEasyPlayer* self, unsigned int channels, void** buffers, unsigned int samples)
{
	if (self != 0 && self->sndout != 0 && self->stmprm.track_play_audio != -1)
	{
		const int status = criMvPly_GetStatus(self->mvply);
		if (status != CRIMVPLY_STATUS_STOP && status != CRIMVPLY_STATUS_DECHDR && status != CRIMVPLY_STATUS_WAIT_PREP)
		{
			void* out[8];
			for (unsigned int i = 0; i < channels; ++i)
			{
				out[i] = buffers[i];
			}
			const unsigned int playable = crimvply_AudioSet1(self->mvply, self->stmprm.audio_prm[self->attached_subaudio_track].m_channels);
			if (playable < samples)
			{
				samples = playable;
			}
			if (samples != 0)
			{
				CriMvPlyWaveInfo info;
				return crimvply_AudioCall1A(self->mvply, self->stmprm.audio_prm[self->attached_subaudio_track].m_channels, out, samples, &info);
			}
		}
	}
	return 0;
}

// the seek to the frame asked (+0x528): from the position given (+0x530) or the one the seek
// tables of the video (+0xBC0) and the alpha (+0xBCC) give, the reader moved there
void CriMvEasyPlayer::crimveasy_SetSeekInfo()
{
	CriMvPlayer* player = mvply;
	if (player->m_header.m_video.m_metadataCount == 0)
	{
		seek_frame_id = 0;
		crimvply_SetDecodeRange(player, 0, 0);
		return;
	}
	const unsigned __int64 given = seek_byte;
	if (given == 0 && seek_frame_id < 1)
	{
		seek_frame_id = 0;
		crimvply_SetDecodeRange(player, 0, 0);
		return;
	}
	if (given != 0)
	{
		freader->Seek(static_cast<long long>(given), 0);
		total_read = seek_byte;
		crimvply_SetDecodeRange(mvply, seek_frame_id, seek_frame_id);
		return;
	}
	int videoFound = 0;
	unsigned __int64 video = 0;
	int alphaFound = 0;
	unsigned __int64 alpha = 0;
	seek_byte = 0;
	criMvPly_CalcSeekPosition(player, player->m_videoMeta, static_cast<int>(player->m_videoMetaSize), seek_frame_id, &video, &videoFound);
	seek_byte = video;
	player = mvply;
	if (player->m_alphaMeta != 0)
	{
		criMvPly_CalcSeekPosition(player, player->m_alphaMeta, static_cast<int>(player->m_alphaMetaSize), seek_frame_id, &alpha, &alphaFound);
		if (alpha < video)
		{
			seek_byte = alpha;
		}
	}
	if (0 < videoFound || 0 < alphaFound)
	{
		freader->Seek(static_cast<long long>(seek_byte), 0);
		total_read = seek_byte;
	}
	crimvply_SetDecodeRange(mvply, seek_frame_id, videoFound);
	crimvply_SetDecodeOption(mvply, alphaFound);
}

// the sound output's channels for the track's (5.0 and 7.0 are given a low-frequency channel)
int CriMvEasyPlayer::adjustNumTrackAudioOut()
{
	const int channels = num_track_audio_data;
	if (channels == 5)
	{
		return 6;
	}
	if (channels == 7)
	{
		return 8;
	}
	return channels;
}

void CriMvEasyPlayer::startModules()
{
	if (stimer != 0)
	{
		stimer->Start();
	}
	if (stmprm.num_audio != 0)
	{
		if (stmprm.track_play_audio != -1 && sndout != 0)
		{
			sndout->Start();
		}
		if (stmprm.num_audio != 0 && attached_subaudio_track != -1 && if_subaudio != 0)
		{
			if_subaudio->Start();
		}
	}
}

// the modules stopped, once (+0x554)
void CriMvEasyPlayer::setNormalErrorStatus()
{
	if (req_stop_modules != 1)
	{
		if (stimer != 0)
		{
			stimer->Stop();
		}
		if (sndout != 0 && stmprm.track_play_audio != -1)
		{
			sndout->Stop();
		}
		if (if_subaudio != 0 && attached_subaudio_track != -1)
		{
			if_subaudio->Stop();
		}
		req_stop_modules = 1;
	}
}

// the file being read closed (once the read under way ends); 0 while that read goes on
int CriMvEasyPlayer::closeFileIfOpening()
{
	if (freader != 0 && input_mode == 1)
	{
		if (exe_open == 1)
		{
			const int status = freader->GetReadStatus();
			if (exe_read != 0 && status != 2)
			{
				return 0;
			}
			if (exe_close != 1)
			{
				supply_stat = 5;
				freader->Close();
				exe_close = 1;
			}
		}
		else if (supply_stat == 1)
		{
			supply_stat = 0;
			return 1;
		}
	}
	return 1;
}

// the decoder run once; whether the player is still busy
int CriMvEasyPlayer::Update(CriError& err)
{
	ERR(err) = 0;
	if (mvply != 0)
	{
		criMvPly_Execute(mvply);
		crimvply_GetDecodedFrames(mvply);
	}
	const int status = GetStatus(CriMv::ErrorContainer);
	if (status != MVEASY_STATUS_STOP && status != MVEASY_STATUS_PLAYEND)
	{
		return 1;
	}
	return 0;
}

void CriMvEasyPlayer::Stop(CriError& err)
{
	ERR(err) = 0;
	if (GetStatus(CriMv::ErrorContainer) != MVEASY_STATUS_STOP)
	{
		setNormalErrorStatus();
		crimvply_RequestStopInCs(mvply);
	}
	resetHandleParameters();
	reinput_cnt = 0;
}

// the clock the movie follows: the sound output (2) while there is audio to play, else the
// system timer (1), else none
int CriMvEasyPlayer::GetMasterTimer(CriError& err)
{
	ERR(err) = 0;
	switch (timertype)
	{
	case 0:
		return 0;
	case 2:
		if ((GetStatus(CriMv::ErrorContainer) == MVEASY_STATUS_STOP || GetStatus(CriMv::ErrorContainer) == MVEASY_STATUS_DECHDR || (stmprm.num_audio != 0 && stmprm.track_play_audio != -1 && sndout != 0)) && sndout != 0)
		{
			return 2;
		}
		break;
	default:
		if (stimer == 0)
		{
			return 0;
		}
		break;
	}
	if (stimer != 0)
	{
		return 1;
	}
	return 0;
}

void CriMvEasyPlayer::SetLoop(int loop, CriError& err)
{
	ERR(err) = 0;
	loop_flag = loop;
}

// the movie's time and its unit; while playing from a seek, the time of the frame sought added
void CriMvEasyPlayer::GetTime(unsigned __int64& time, unsigned __int64& unit, CriError& err)
{
	ERR(err) = 0;
	time = time_count;
	unit = time_unit.m_value;
	if (GetStatus(CriMv::ErrorContainer) == MVEASY_STATUS_PLAYING && 0 < seek_frame_id)
	{
		float offset = static_cast<float>(seek_frame_id * 1000.0 / static_cast<float>(stmprm.framerate));
		if (GetMasterTimer(CriMv::ErrorContainer) == 2)
		{
			offset = static_cast<float>((offset + kFrameTime) / kFrameTime * kFrameTime);
		}
		time += static_cast<__int64>(static_cast<double>(unit) * offset);
	}
}

// the movie's streaming parameters once its header is read, with the buffering time (+0x378,
// else the default) and the loop flag (+0x2F8); no audio track without a sound output
int CriMvEasyPlayer::GetMovieInfo(CriMvStreamingParameters& params, CriError& err)
{
	ERR(err) = 0;
	const int status = criMvPly_GetStatus(mvply);
	if ((status < 0 || (1 < status && status != CRIMVPLY_STATUS_ERROR)) && mvply->m_error != 1)
	{
		CriMvStreamingParameters* const out = &params;
		criMvPly_GetStreamingParameters(mvply, out);
		float buffering;
		if (!(user_buffering_sec > 0.0f))
		{
			buffering = static_cast<float>(g_crimveasy_PlayerCount);
		}
		else
		{
			buffering = user_buffering_sec;
		}
		out->buffering_time = buffering;
		out->num_frame_pool = npools;
		if (sndout == 0)
		{
			out->track_play_audio = 0xFFFFFFFF;
		}
		return 1;
	}
	return 0;
}

// at the end of the file, back to its start when looping (+0x308), counted (+0x4F8)
void CriMvEasyPlayer::executeLoopServer()
{
	if (loop_flag != 0 && input_mode == 1)
	{
		const __int64 size = fsize_byte;
		if (size != -1 && size <= total_read && freader != 0)
		{
			freader->Seek(0, 0);
			++reinput_cnt;
			total_read = 0;
		}
	}
}

int CriMvEasyPlayer::isEndReadFile()
{
	int result = 0;
	if (input_mode == 1)
	{
		const __int64 size = fsize_byte;
		if (size != -1 && total_read >= size)
		{
			result = 1;
		}
	}
	return result;
}

// a center voice track (+0x504) of one channel beside the main track, with the channel there
int CriMvEasyPlayer::isAvailableCenterVoice()
{
	const int track = usr_voice_track;
	if (-1 < track && track < 0x20 && track != stmprm.track_play_audio && stmprm.audio_prm[track].m_channels == 1)
	{
		return center_ch + 1 <= stmprm.audio_prm[stmprm.track_play_audio].m_channels;
	}
	return 0;
}

// a sub-audio track (+0x510) present beside the main track, with an output for it
int CriMvEasyPlayer::isAvailableSubAudio()
{
	if (if_subaudio != 0)
	{
		const int track = usr_subaudio_track;
		if (-1 < track && track < 0x20 && stmprm.audio_prm[track].m_channels != 0)
		{
			return track != stmprm.track_play_audio;
		}
	}
	return 0;
}

int CriMvEasyPlayer::attachCenterVoice()
{
	const int result = criMvPly_AttachSubAudio(mvply, heap, usr_voice_track);
	if (result == 1)
	{
		voice_attached_track = usr_voice_track;
	}
	return result;
}

int CriMvEasyPlayer::attachSubAudioHandle()
{
	const int result = criMvPly_AttachSubAudio(mvply, heap, usr_subaudio_track);
	if (result == 1)
	{
		attached_subaudio_track = usr_subaudio_track;
	}
	return result;
}

// the cue points (0x28 bytes each) from the frame sought to the time now, each handed to the
// callback (+0x538) once
void CriMvEasyPlayer::executeCuePointServer()
{
	CriMvCuePointInfo* const info = &mvply->m_cuePointInfo;
	if (info->m_count == 0 || info->m_points == 0 || cbfunc_cuepoint == 0 || GetStatus(CriMv::ErrorContainer) != MVEASY_STATUS_PLAYING)
	{
		return;
	}
	unsigned __int64 time;
	unsigned __int64 unit;
	GetTime(time, unit, CriMv::ErrorContainer);
	const float now = static_cast<float>(static_cast<double>(time) * 1000.0 / static_cast<double>(unit));
	const float start = static_cast<float>(seek_frame_id * 1000.0 / static_cast<float>(stmprm.framerate) * 1000.0);
	for (unsigned int i = 0; i < info->m_count; ++i)
	{
		CriMvCuePoint* const point = &info->m_points[i];
		if (point->m_fired == 0)
		{
			const float at = static_cast<float>(static_cast<double>(point->m_time) * 1000.0 / static_cast<double>(point->m_timeUnit64));
			if (!(at < start))
			{
				if (now < at)
				{
					return;
				}
				const CriMvCuePointCallback callback = cbfunc_cuepoint;
				if (callback != 0)
				{
					callback(this, point, usrobj_cuepoint);
					++point->m_fired;
				}
			}
		}
	}
}

void CriMvEasyPlayer::crimveasy_occurError(const char* message)
{
	error_flag = 1;
	setNormalErrorStatus();
	criErr_Notify(0, message);
}

void CriMvEasyPlayer::crimveasy_occurWarning(void* object, const char* message, unsigned int code)
{
	criErr_NotifyAll(0, message, code, 0, object);
}

void CriMvEasyPlayer::crimveasy_copyToGlobalErrMsg(const char* message, const char* detail)
{
	const unsigned int length = strlen(message);
	memset(CriMv::ErrorMessage, 0, 0x100);
	strcpy_s(CriMv::ErrorMessage, 0x100, message);
	strncat_s(CriMv::ErrorMessage, 0x100, detail, 0xFF - length);
}

// the easy player's defaults: the sound output as the master timer, no file, no tracks
// attached, the read ratio 0.8, the audio track 100 (the first present)
void CriMvEasyPlayer::initializeHandleParameters()
{
	timertype = 1;
	npools = 1;
	time_unit.m_low = 1;
	pre_ezstat = 0;
	user_stmprm_flag = 0;
	loop_flag = 0;
	pause_flag = 0;
	time_count = 0;
	time_unit.m_high = 0;
	total_read = 0;
	fsize_byte = -1;
	input_src = 0;
	input_mode = 0;
	supply_stat = 0;
	terminate_flag = 0;
	req_stop_modules = 0;
	is_ready_next_data = 0;
	memset(file_name, 0, 0x100);
	user_buffering_sec = 0.0f;
	dataptr = 0;
	datasize = 0;
	center_ch = 4;
	usr_voice_track = -1;
	voice_attached_track = -1;
	usr_subaudio_track = -1;
	attached_subaudio_track = -1;
	user_max_bitrate = 0;
	user_max_chunk_size = 0;
	user_min_buffer_size = 0;
	usr_subtitle_channel = -1;
	track_play_audio = 100;
	seek_frame_id = 0;
	seek_byte = 0;
	cbfunc_file_request = 0;
	usrobj_file_request = 0;
	ERR(CriMv::ErrorContainer) = 0;
	cbfunc_cuepoint = 0;
	usrobj_cuepoint = 0;
	if (mvply != 0)
	{
		mvply->m_readRatio = 0.8f;
		criMvPly_SetAudioTrack(mvply, track_play_audio);
	}
	resetHandleParameters();
	compare_mode = 0;
	SetCompareFrameTimeCallback(criMvEasyPlayer_CompareFrameTime, 0, CriMv::ErrorContainer);
	accuracy_system_tmr_msec = 1.0f;
	accuracy_audio_tmr_msec = 5.4f;
	fluctuation_system = 1.0f;
	fluctuation_adjust = 1.0f;
}

// the sound outputs' callbacks: the buffers silenced, then filled
int crimveasy_SoundCbMainFloat(void* object, unsigned int channels, void** buffers, unsigned int samples)
{
	if (object == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < channels; ++i)
	{
		memset(buffers[i], 0, samples * 4);
	}
	return crimveasy_FillMainFloat(static_cast<CriMvEasyPlayer*>(object), channels, buffers, samples);
}

int crimveasy_SoundCbMainInt16(void* object, unsigned int channels, void** buffers, unsigned int samples)
{
	if (object == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < channels; ++i)
	{
		memset(buffers[i], 0, samples * 2);
	}
	return crimveasy_FillMainInt16(static_cast<CriMvEasyPlayer*>(object), channels, buffers, samples);
}

int crimveasy_SoundCbSubFloat(void* object, unsigned int channels, void** buffers, unsigned int samples)
{
	if (object == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < channels; ++i)
	{
		memset(buffers[i], 0, samples * 4);
	}
	return crimveasy_FillSubFloat(static_cast<CriMvEasyPlayer*>(object), channels, buffers, samples);
}

int crimveasy_SoundCbSubInt16(void* object, unsigned int channels, void** buffers, unsigned int samples)
{
	if (object == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < channels; ++i)
	{
		memset(buffers[i], 0, samples * 2);
	}
	return crimveasy_FillSubInt16(static_cast<CriMvEasyPlayer*>(object), channels, buffers, samples);
}

// whether the sound outputs have stopped (their callbacks then cleared) and the file is closed
int CriMvEasyPlayer::isCompleteStopModules()
{
	if (sndout != 0 && stmprm.track_play_audio != -1)
	{
		const int status = sndout->GetStatus();
		if (status != 0 && status != 2)
		{
			return 0;
		}
		sndout->SetCallback(0, 0);
		sndout->SetCallbackGetSint16PcmData(0, 0);
		if (if_subaudio != 0 && attached_subaudio_track != -1)
		{
			if_subaudio->SetCallback(0, 0);
			if_subaudio->SetCallbackGetSint16PcmData(0, 0);
		}
	}
	if (freader != 0 && input_mode == 1 && (exe_open == 1 || exe_close == 1))
	{
		const int status = freader->GetCloseStatus();
		if (status != 2)
		{
			if (status == 3)
			{
				exe_close = 0;
				exe_open = 0;
				total_read = 0;
				fsize_byte = -1;
				criErr_NotifyAll(0, "E07012302M: File Close Error", 0, 0, this);
				return 1;
			}
			return 0;
		}
		exe_close = 0;
		exe_open = 0;
		total_read = 0;
		fsize_byte = -1;
		supply_stat = req_stop_modules != 1;
	}
	return 1;
}

// the subtitle buffer freed, the sound outputs destroyed and the audio decoders detached
void CriMvEasyPlayer::freeAndDestroyModules()
{
	if (sbtbuf != 0)
	{
		criHeap_Free(heap, sbtbuf);
		sbtbuf = 0;
	}
	if (sndout != 0)
	{
		sndout->Release();
	}
	if (if_subaudio != 0)
	{
		if_subaudio->Release();
	}
	criMvPly_DetachSubAudio(mvply);
	voice_attached_track = -1;
	criMvPly_DetachSubAudio(mvply);
	attached_subaudio_track = -1;
	crimvply_ReleaseResourcesInCs(mvply);
	num_track_audio_data = 0;
	num_track_audio_out = 0;
}

// the movie's time from the master timer: the system timer's, or the sound output's (its last
// while it is stopped; while its time stands still the system timer's time since then added)
void CriMvEasyPlayer::SyncMasterTimer(CriError& err)
{
	ERR(err) = 0;
	unsigned __int64 soundTime = 0;
	unsigned __int64 soundUnit = 1;
	unsigned __int64 timerTime = 0;
	unsigned __int64 timerUnit = 1;
	if (req_start_modules == 1 && pause_flag == 0)
	{
		startModules();
		req_start_modules = 0;
	}
	const int status = GetStatus(CriMv::ErrorContainer);
	if (status == MVEASY_STATUS_STOP || status == MVEASY_STATUS_PLAYEND || status == MVEASY_STATUS_ERROR || req_stop_modules == 1)
	{
		return;
	}
	if (stimer != 0)
	{
		stimer->GetTime(&timerTime, &timerUnit);
	}
	switch (GetMasterTimer(CriMv::ErrorContainer))
	{
	case 1:
		time_count = timerTime;
		time_unit.m_value = timerUnit;
		break;
	case 2:
		if (sndout->GetStatus() == 0)
		{
			time_count = time_prev_audio_count;
			time_unit.m_value = time_prev_audio_unit;
		}
		else
		{
			sndout->GetTime(&soundTime, &soundUnit);
			__int64 extra = 0;
			if (crimvply_AudioReset0(mvply) == 1 && soundTime == time_prev_audio_count && GetStatus(CriMv::ErrorContainer) == MVEASY_STATUS_PLAYING && stimer != 0)
			{
				if (time_ofs_count == 0)
				{
					time_ofs_count = time_syslog_count;
					time_ofs_unit = time_syslog_unit;
				}
				const float elapsed = static_cast<float>(static_cast<double>(timerTime - time_ofs_count) / static_cast<double>(time_ofs_unit));
				extra = static_cast<__int64>(elapsed * static_cast<double>(soundUnit));
			}
			time_count = extra + soundTime;
			time_unit.m_value = soundUnit;
			time_prev_audio_count = soundTime;
			time_prev_audio_unit = soundUnit;
		}
		break;
	default:
		time_count = 0;
		time_unit.m_value = 1;
		break;
	}
	time_syslog_count = timerTime;
	time_syslog_unit = timerUnit;
}

// the file to play (its name kept, at most 0xFF characters), read by the caller's reader
void CriMvEasyPlayer::SetFile(const char* path, CriError& err)
{
	ERR(err) = 0;
	if (freader != 0)
	{
		input_src = 1;
		input_mode = 1;
		unsigned int length = strlen(path);
		if (0x100 < static_cast<int>(length))
		{
			length = 0xFF;
		}
		memset(file_name, 0, 0x100);
		memcpy(file_name, path, length);
		dataptr = 0;
		datasize = 0;
		exe_read = 0;
		is_ready_next_data = 1;
		return;
	}
	CriMvEasyPlayer::crimveasy_copyToGlobalErrMsg("E09031801M: File name could be set to the EasyPlayer without FileReaderInterface.", file_name);
	ERR(err) = -1;
	exe_read = 0;
}

// the times cleared, the movie data asked for (+0x518) when none was set, the file opened and
// the decoding started
void CriMvEasyPlayer::startInputAndDecoding()
{
	terminate_flag = 0;
	req_stop_modules = 0;
	req_start_modules = 0;
	time_count = 0;
	time_unit.m_low = 1;
	time_unit.m_high = 0;
	memset(sbtinfo, 0, 0x38);
	sbt_start_msec = 0;
	sbt_end_msec = 0;
	if (is_ready_next_data == 0)
	{
		const CriMvDataRequestCallback callback = cbfunc_file_request;
		if (callback != 0)
		{
			callback(this, usrobj_file_request);
		}
		if (is_ready_next_data == 0)
		{
			crimveasy_copyToGlobalErrMsg("E09031805M: Movie data was not set.", " ");
			error_flag = 1;
			setNormalErrorStatus();
			criErr_Notify(0, CriMv::ErrorMessage);
			return;
		}
	}
	change_file_mode = 1;
	supply_stat = 1;
	crimvply_StartLocked(mvply);
	pre_ezstat = GetStatus(CriMv::ErrorContainer);
}

// the movie's streaming parameters with the buffer sizes asked for at least
void CriMvEasyPlayer::GetStreamingParameters(CriMvStreamingParameters& params, CriError& err)
{
	if (GetMovieInfo(params, err) == 0)
	{
		return;
	}
	CriMvStreamingParameters* const out = &params;
	unsigned int minimum = user_max_bitrate;
	if (minimum != 0 && out->max_bitrate < minimum)
	{
		out->max_bitrate = minimum;
	}
	minimum = user_max_chunk_size;
	if (minimum != 0 && out->max_chunk_size < minimum)
	{
		out->max_chunk_size = minimum;
	}
	minimum = user_min_buffer_size;
	if (minimum != 0 && out->min_buffer_size < minimum)
	{
		out->min_buffer_size = minimum;
	}
}

// the file read into the player's input: a read finished is put in (its size added to the
// position), a failed one is an error; then the next chunk the player has room for is read
void CriMvEasyPlayer::supplyDataFromStreamer()
{
	CriSjChunk* const chunk = &read_crick;
	if (mvply == 0)
	{
		return;
	}
	CriMvFileReaderInterface* const reader = freader;
	if (reader == 0 || input_mode != 1 || isEndReadFile() == 1)
	{
		return;
	}
	if (exe_read == 1)
	{
		const int status = reader->GetReadStatus();
		if (status != 2)
		{
			if (status == 3)
			{
				exe_read = 0;
				if (chunk->m_data != 0)
				{
					criMvPly_PutInputChunk(mvply, chunk, 0);
					chunk->m_data = 0;
				}
				if (error_flag != 1)
				{
					crimveasy_copyToGlobalErrMsg("E07020601M: File Open Error - ", file_name);
					crimveasy_occurError(CriMv::ErrorMessage);
				}
				crimveasy_occurWarning(this, "E07012301M: Read Error", 0);
				return;
			}
			if (exe_open != 0 || exe_close != 0)
			{
				return;
			}
			exe_read = 0;
			criMvPly_PutInputChunk(mvply, chunk, 0);
			return;
		}
		const long long size = freader->GetReadSize();
		total_read += size;
		exe_read = 0;
		criMvPly_PutInputChunk(mvply, chunk, static_cast<int>(size));
		if (isEndReadFile() == 1)
		{
			return;
		}
	}
	if (error_flag != 1 && supply_stat == 3)
	{
		CriMvPlayer* const player = mvply;
		if (player->m_inputFree <= player->m_inputWanted)
		{
			crimvply_GetInputChunk(player, chunk);
			if (chunk->m_size != 0)
			{
				freader->Read(chunk->m_data, chunk->m_size);
				exe_read = 1;
				return;
			}
			criMvPly_PutInputChunk(mvply, chunk, 0);
		}
	}
}

// at the end of the file (not looping): the next movie asked for (+0x518); one set is opened
// once this file is closed, else the player is told the input ended
void CriMvEasyPlayer::executeReadEndServer()
{
	if (change_file_mode != 1 && input_mode == 1)
	{
		const __int64 size = fsize_byte;
		if (size != -1 && size <= total_read && terminate_flag != 1)
		{
			const CriMvDataRequestCallback callback = cbfunc_file_request;
			if (callback != 0)
			{
				callback(this, usrobj_file_request);
			}
			if (is_ready_next_data == 1)
			{
				change_file_mode = 1;
				supply_stat = 4;
				return;
			}
			crimvply_SetStopFlags(mvply);
			terminate_flag = 1;
		}
	}
}

// the file closed when asked (+0x3E4 4), then waited for
void CriMvEasyPlayer::executeFileCloseServer()
{
	if (freader != 0)
	{
		if (supply_stat == 4)
		{
			supply_stat = 5;
			freader->Close();
			exe_close = 1;
		}
		if (supply_stat == 5 && freader != 0 && input_mode == 1)
		{
			switch (freader->GetCloseStatus())
			{
			case 2:
				exe_close = 0;
				exe_open = 0;
				total_read = 0;
				fsize_byte = -1;
				if (req_stop_modules == 1)
				{
					supply_stat = 0;
					change_file_mode = 0;
					return;
				}
				supply_stat = 1;
				break;
			case 3:
				exe_close = 0;
				exe_open = 0;
				total_read = 0;
				fsize_byte = -1;
				crimveasy_occurWarning(this, "E07050101M: File Close Error", 0);
				break;
			}
		}
	}
}

// the reader chosen (+0x3D4: the caller's or the memory reader), the file opened and waited
// for; once open its size is taken and the reader rewound
void CriMvEasyPlayer::executeFileOpenServer()
{
	if (input_src == 1)
	{
		freader = ext_reader;
	}
	else if (input_src == 2)
	{
		freader = mem_reader;
	}
	if (freader != 0 && change_file_mode != 0)
	{
		if (supply_stat == 1)
		{
			exe_open = 1;
			supply_stat = 2;
			freader->Open(file_name);
		}
		if (supply_stat == 2 && freader != 0 && exe_open == 1)
		{
			const int status = freader->GetOpenStatus();
			if (status == 2)
			{
				if (fsize_byte == -1 && exe_close == 0)
				{
					fsize_byte = freader->GetFileSize();
					freader->Seek(0, 0);
				}
				change_file_mode = 0;
				is_ready_next_data = 0;
				supply_stat = 3;
				return;
			}
			if (status == 3)
			{
				change_file_mode = 0;
				is_ready_next_data = 0;
				exe_close = 0;
				exe_open = 0;
				total_read = 0;
				fsize_byte = -1;
				supply_stat = 0;
				if (error_flag != 1)
				{
					crimveasy_copyToGlobalErrMsg("E07020601M: File Open Error - ", file_name);
					crimveasy_occurError(CriMv::ErrorMessage);
				}
			}
		}
	}
}

CriMvEasyPlayer::~CriMvEasyPlayer()
{
}

// an easy player (0x560 bytes from the heap given) over a new movie player, with the caller's
// reader, sound output and system timer and a memory reader of its own
CriMvEasyPlayer* crimveasy_Create(_criheap_struct* heap, CriMvFileReaderInterface* reader, CriMvSystemTimerInterface* timer, CriMvSoundInterface* sound, CriError& err)
{
	g_crimveasy_VersionString = "\nCRI Movie/PCx86 Ver.2.00 Build:Mar 20 2009 19:33:02\n\0Append: MSC1400\n";
	ERR(err) = 0;
	if (!CriMv::IsLibraryInitialized())
	{
		criErr_NotifyAll(0, "E09031802M: Need to call CriMv::Initialize() before CriMvEasyPlayer::Create().", 0, 0, 0);
		ERR(err) = -1;
		return 0;
	}
	CriMvEasyPlayer* const easy = new (heap, "CriMvEasyPlayer", 4) CriMvEasyPlayer;
	if (easy == 0)
	{
		ERR(err) = -1;
		return 0;
	}
	CriMvEasyPlayer* const self = easy;
	CriMvPlayer* const player = criMvPly_Create(heap);
	self->mvply = player;
	if (player == 0)
	{
		ERR(err) = -1;
		delete easy;
		return 0;
	}
	criMvPly_SetSoundOutputBufferSamples(player, 8000);
	self->heap = heap;
	self->freader = reader;
	self->stimer = timer;
	self->sndout = sound;
	self->ext_reader = reader;
	self->mem_reader = static_cast<CriMvEasyFileReaderMem*>(CriMvEasyFileReaderMem::Create(heap));
	if (self->sndout != 0)
	{
		crimvply_SetAudioMode(self->mvply, self->sndout->GetPcmFormat() == 0);
	}
	self->if_subaudio = 0;
	self->initializeHandleParameters();
	++g_crimveasy_PlayerCount;
	return easy;
}

// the work buffers for the movie, the subtitle buffer and the sound outputs (the main track's,
// the center voice and the sub audio), their callbacks set for the samples they take
int CriMvEasyPlayer::allocAndCreateModules()
{
	if (user_stmprm_flag != 1)
	{
		GetStreamingParameters(stmprm, CriMv::ErrorContainer);
	}
	if (stmprm.is_playable == 0)
	{
		error_flag = 1;
		setNormalErrorStatus();
		criErr_Notify(0, "E08020501M: This movie is not playable on this platform.");
		return 0;
	}
	stmprm.channel_play_subtitle = usr_subtitle_channel;
	void* const subtitles = criHeap_AllocFix(heap, stmprm.max_subtitle_size, "CriMvEasy: SubtitleBuffer", 4);
	sbtbuf = subtitles;
	if (subtitles == 0)
	{
		error_flag = 1;
		setNormalErrorStatus();
		criErr_Notify(0, "E07020101M: Failed allocate subtitle buffer.");
		return 0;
	}
	if (crimvply_AllocateWorkBufferLocked(mvply, heap, &stmprm) != 1)
	{
		error_flag = 1;
		setNormalErrorStatus();
		criErr_Notify(0, "E07020201M: Failed criMvPly_AllocateWorkBuffer().");
		return 0;
	}
	CriMvSoundInterface* const sound = sndout;
	if (stmprm.track_play_audio != -1 && sound != 0)
	{
		const CriMvAudioHeader* const track = &stmprm.audio_prm[stmprm.track_play_audio];
		num_track_audio_data = static_cast<int>(track->m_channels);
		const int channels = adjustNumTrackAudioOut();
		num_track_audio_out = channels;
		if (sound->Create(heap, channels, track->m_samplingRate) == 0)
		{
			crimveasy_occurError("E07020102M: Failed create SoundOutput.");
			return 0;
		}
		if (sndout->GetPcmFormat() == 0)
		{
			sndout->SetCallback(crimveasy_SoundCbMainFloat, this);
		}
		else
		{
			sndout->SetCallbackGetSint16PcmData(crimveasy_SoundCbMainInt16, this);
		}
		if (isAvailableCenterVoice() == 1 && attachCenterVoice() != 1)
		{
			crimveasy_occurError("E07020202M: Failed attach Center Voice.");
			return 0;
		}
		if (isAvailableSubAudio() == 1)
		{
			if (attachSubAudioHandle() != 1)
			{
				crimveasy_occurError("E08012401M: Failed attach SubAudio handle.");
				return 0;
			}
			const CriMvAudioHeader* const sub = &stmprm.audio_prm[usr_subaudio_track];
			if (if_subaudio->Create(heap, sub->m_channels, sub->m_samplingRate) == 0)
			{
				crimveasy_occurError("E08012402M: Failed create SoundOutput.");
				return 0;
			}
			if (if_subaudio->GetPcmFormat() == 0)
			{
				if_subaudio->SetCallback(crimveasy_SoundCbSubFloat, this);
				return 1;
			}
			if_subaudio->SetCallbackGetSint16PcmData(crimveasy_SoundCbSubInt16, this);
		}
	}
	return 1;
}

void CriMvEasyPlayer::Prepare(CriError& err)
{
	ERR(err) = 0;
	req_decode_header_flag = 1;
	startInputAndDecoding();
}

void CriMvEasyPlayer::Start(CriError& err)
{
	ERR(err) = 0;
	req_prepare_flag = 1;
	if (req_decode_header_flag == 1)
	{
		req_decode_header_flag = 0;
		return;
	}
	startInputAndDecoding();
}

void CriMvEasyPlayer::Resume(CriError& err)
{
	ERR(err) = 0;
	if (req_prepare_flag != 1 && req_decode_header_flag != 1)
	{
		startInputAndDecoding();
		return;
	}
	req_decode_header_flag = 0;
	req_prepare_flag = 0;
}

// a step of the easy player: errors of the decoder and the sound output, the player run and its
// input supplied; on an error, once stopped, the modules destroyed; else the file servers, the
// cue points, and the player's state advanced: the modules created once the header is read
// (unless only preparing), the modules started once decoding (unless waiting to start), the
// modules destroyed once stopped
void CriMvEasyPlayer::executeUpdate(CriError& err)
{
	ERR(err) = 0;
	if (error_flag != 1)
	{
		if (mvply->m_error == 1)
		{
			error_flag = 1;
			setNormalErrorStatus();
			criErr_Notify(0, "E09031001M: Decoder core error.");
			error_flag = 1;
		}
		if (sndout != 0 && stmprm.track_play_audio != -1 && sndout->GetStatus() == 2)
		{
			crimveasy_occurError("E09031002M: Sound Output module error.");
			error_flag = 1;
		}
	}
	crimvply_UpdatePlaying(mvply);
	supplyDataFromStreamer();
	if (error_flag == 1)
	{
		const int status = criMvPly_GetStatus(mvply);
		if ((status == CRIMVPLY_STATUS_WAIT_PLAYEND || status == CRIMVPLY_STATUS_WAIT_STOP) && closeFileIfOpening() != 0)
		{
			executeFileCloseServer();
			if (isCompleteStopModules() == 1)
			{
				req_stop_modules = 0;
				freeAndDestroyModules();
				crimvply_IncrementStateLocked(mvply);
				error_flag = 0;
			}
		}
		return;
	}
	executeLoopServer();
	executeReadEndServer();
	executeFileCloseServer();
	executeFileOpenServer();
	executeCuePointServer();
	const int status = criMvPly_GetStatus(mvply);
	switch (status)
	{
	case 2:
		if (req_decode_header_flag == 1)
		{
			break;
		}
		allocAndCreateModules();
		if (error_flag == 1)
		{
			ERR(err) = -1;
			break;
		}
		crimveasy_SetSeekInfo();
		crimvply_IncrementStateLocked(mvply);
		break;
	case 4:
		if (req_prepare_flag == 1)
		{
			break;
		}
		req_start_modules = 1;
		crimvply_IncrementStateLocked(mvply);
		break;
	case 6:
	case 9:
		setNormalErrorStatus();
		if (closeFileIfOpening() == 0 || isCompleteStopModules() != 1)
		{
			break;
		}
		req_stop_modules = 0;
		freeAndDestroyModules();
		if (status == CRIMVPLY_STATUS_WAIT_PLAYEND)
		{
			resetHandleParameters();
		}
		pause_flag = 0;
		crimvply_IncrementStateLocked(mvply);
		break;
	}
	pre_ezstat = GetStatus(CriMv::ErrorContainer);
}
