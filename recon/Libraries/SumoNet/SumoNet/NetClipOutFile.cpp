
#include "NetClipOutFile.h"

#include "NetLocals.h"
#include "SumoNetBoardsSteam.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include <new>
// A SumoTool memory release (not a block freed as an array). Nothing references it. The name is descriptive.
#include "SlMemory/Common/SlMemory.h"
#include "NetLocalPlayer.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace
{
	const unsigned char kDownload_Busy = 1;
	const unsigned char kDownload_Failed = 2;
	const unsigned char kDownload_Done = 4;

	// every local that is no guest added to the file's own locals (none may fail)
	bool AddLocals(SumoNet::NetLocals& own, const SumoNet::NetLocals& locals)
	{
		for (int i = 0; i < locals.GetNumLocals(); ++i)
		{
			const SumoNet::NetLocalPlayer& player = locals.m_players[i];
			if (!locals.IsGuest(i) && !own.Add(player.m_padIndex, false))
			{
				return false;
			}
		}
		return true;
	}
}

NetClipOutFile::NetClipOutFile()
{
	m_state = StateType_Idle;
	m_pClip = 0;
	m_pCopy = 0;
}

NetClipOutFile::~NetClipOutFile()
{
	FreeBuffers();
}

// a clip to upload with the score (copied into a buffer of its own) for every local player
void NetClipOutFile::Start(unsigned long long score, const void* clip, unsigned int size, const SumoNet::NetLocals& locals, const unsigned int* boardId)
{
	const int state = m_state;
	if (!IsBusy() && !locals.IsGuest(0) && boardId != 0)
	{
		if (state == StateType_Failed)
		{
			return;
		}
		if (AddLocals(m_locals, locals))
		{
			m_score = static_cast<int>(score);
			m_extra = static_cast<int>(score >> 32);
			void* const copy = operator new(size);
			if (clip != 0 && copy != 0)
			{
				m_pClip = const_cast<void*>(clip);
				m_clipSize = size;
				m_pCopy = copy;
				m_copySize = size;
				memcpy(copy, clip, size);
				m_state = StateType_Started;
				m_pBoardId = boardId;
				return;
			}
		}
	}
	m_state = StateType_Failed;
}

void NetClipOutFile::Update()
{
	const int state = m_state;
	if (state == StateType_Failed)
	{
		return;
	}
	if (state == StateType_Started)
	{
		m_pClip = 0;
		if (m_pBoardId != 0)
		{
			Write(m_pBoardId);
			m_state = StateType_Uploading;
			return;
		}
		Write(m_pOtherBoardId);
		m_state = StateType_UploadingOther;
		return;
	}
	if (state == StateType_Uploading)
	{
		FinishWrite();
	}
}

bool NetClipOutFile::IsBusy() const
{
	return m_state != StateType_Failed && 0 < m_state && m_state < StateType_Done;
}

bool NetClipOutFile::HasFailed() const
{
	if (m_state == StateType_Failed)
	{
		return true;
	}
	return false;
}

// every local's uploader started on the board (each finds the board first)
void NetClipOutFile::Write(const unsigned int* boardId)
{
	for (int i = 0; i < m_locals.m_count; ++i)
	{
		SumoNet::NetClipOutFile* const uploader = &m_uploaders[i];
		const int score = m_score;
		const int extra = m_extra;
		void* const copy = m_pCopy;
		const unsigned int size = m_copySize;
		const int state = uploader->m_state;
		if (state == SumoNet::NetClipOutFile::StateType_Failed)
		{
			continue;
		}
		if (state == SumoNet::NetClipOutFile::StateType_Finding || state == SumoNet::NetClipOutFile::StateType_Uploading || state == SumoNet::NetClipOutFile::StateType_Sharing)
		{
			RaceNetDebugPrintf("NetClipOutFile::Write - unable to start processing\n");
			uploader->m_state = SumoNet::NetClipOutFile::StateType_Failed;
			continue;
		}
		uploader->m_index = static_cast<unsigned char>(i);
		memcpy(&uploader->m_locals, &m_locals, sizeof(m_locals));
		uploader->m_score = score;
		uploader->m_boardId = *boardId;
		uploader->m_pClip = copy;
		uploader->m_leaderboard = 0;
		uploader->m_clipSize = size;
		uploader->m_extra = extra;
		uploader->m_state = SumoNet::NetClipOutFile::StateType_Finding;
		const SteamAPICall_t call = SumoNetBoardsSteam::FindLeaderboard(*boardId);
		if (call == 0)
		{
			uploader->m_state = SumoNet::NetClipOutFile::StateType_Failed;
			continue;
		}
		uploader->m_findResult.Set(call, uploader, &SumoNet::NetClipOutFile::OnFindLeaderboard);
	}
}

// the uploads finished: the copy freed (the clip in EAX)
void NetClipOutFile::FinishWrite()
{
	if (!AreUploadsBusy())
	{
		operator delete(m_pCopy);
		m_pCopy = 0;
		m_state = StateType_Done;
	}
}

// an uploader still busy; a failed one fails the clip (the clip in EDI)
bool NetClipOutFile::AreUploadsBusy()
{
	bool busy = false;
	for (int i = 0; i < m_locals.m_count; ++i)
	{
		const int state = m_uploaders[i].m_state;
		if (state == SumoNet::NetClipOutFile::StateType_Failed)
		{
			m_state = StateType_Failed;
			return false;
		}
		if (state == SumoNet::NetClipOutFile::StateType_Finding || state == SumoNet::NetClipOutFile::StateType_Uploading || state == SumoNet::NetClipOutFile::StateType_Sharing)
		{
			busy = true;
		}
	}
	return busy;
}

// (the clip in EDI)
void NetClipOutFile::FreeBuffers()
{
	if (m_pClip != 0)
	{
		MemFree(m_pClip);
	}
	if (m_pCopy != 0)
	{
		MemFree(m_pCopy);
	}
}

SumoNet::NetClipOutFile::NetClipOutFile()
{
	m_state = StateType_Idle;
	m_leaderboard = 0;
}

SumoNet::NetClipOutFile::~NetClipOutFile()
{
	m_leaderboard = 0;
}

void SumoNet::NetClipOutFile::OnUGCSet(LeaderboardUGCSet_t* result, bool ioFailure)
{
	if (result->m_eResult == k_EResultOK && !ioFailure)
	{
		m_state = StateType_Done;
		return;
	}
	m_state = StateType_Failed;
}

// the shared clip attached to the board (a busy Steam is left to answer again)
void SumoNet::NetClipOutFile::OnFileShared(RemoteStorageFileShareResult_t* result, bool ioFailure)
{
	if (result->m_eResult == k_EResultBusy)
	{
		return;
	}
	if (result->m_eResult == k_EResultOK && !ioFailure)
	{
		const SteamAPICall_t call = SteamUserStats()->AttachLeaderboardUGC(m_leaderboard, result->m_hFile);
		if (call != 0)
		{
			m_ugcSetResult.Set(call, this, &SumoNet::NetClipOutFile::OnUGCSet);
			return;
		}
	}
	m_state = StateType_Failed;
}

// the score uploaded: the clip written to Steam Cloud (named after the board, when it fits the
// quota) and shared
void SumoNet::NetClipOutFile::OnScoreUploaded(LeaderboardScoreUploaded_t* result, bool ioFailure)
{
	if (result->m_bSuccess != 0 && !ioFailure && SteamUserStats() != 0 && SteamRemoteStorage() != 0)
	{
		int total = 0;
		int available = 0;
		SteamRemoteStorage()->GetQuota(&total, &available);
		if (available >= m_clipSize)
		{
			const char* const name = SteamUserStats()->GetLeaderboardName(result->m_hSteamLeaderboard);
			if (SteamRemoteStorage()->FileWrite(name, m_pClip, m_clipSize))
			{
				const SteamAPICall_t call = SteamRemoteStorage()->FileShare(name);
				if (call != 0)
				{
					m_state = StateType_Sharing;
					m_shareResult.Set(call, this, &SumoNet::NetClipOutFile::OnFileShared);
					return;
				}
			}
		}
	}
	m_state = StateType_Failed;
}

// the board found: the score uploaded, the best kept
void SumoNet::NetClipOutFile::OnFindLeaderboard(LeaderboardFindResult_t* result, bool ioFailure)
{
	if (result->m_bLeaderboardFound != 0 && !ioFailure && SteamUserStats() != 0)
	{
		m_leaderboard = result->m_hSteamLeaderboard;
		m_state = StateType_Uploading;
		const SteamAPICall_t call = SteamUserStats()->UploadLeaderboardScore(
			m_leaderboard, k_ELeaderboardUploadScoreMethodKeepBest,
			m_score, 0, 0);
		if (call != 0)
		{
			m_uploadResult.Set(call, this, &SumoNet::NetClipOutFile::OnScoreUploaded);
			return;
		}
	}
	m_state = StateType_Failed;
}

NetClipInFile::NetClipInFile()
{
	m_download.m_flags &= ~(kDownload_Busy | kDownload_Failed | kDownload_Done);
	m_state = StateType_Idle;
	m_pBuffer = 0;
}

NetClipInFile::~NetClipInFile()
{
}

// the clip attached to a row downloaded into the buffer (the third argument is not used)
void NetClipInFile::Start(const unsigned long long* handle, const SumoNet::NetLocals& locals, const unsigned int*, void* buffer, unsigned int size)
{
	const int state = m_state;
	if ((state == StateType_Failed || state != StateType_Downloading) && !locals.IsGuest(0))
	{
		if (state == StateType_Failed)
		{
			return;
		}
		m_pBuffer = buffer;
		if (buffer != 0)
		{
			m_download.Start(handle, buffer, size);
			m_state = StateType_Downloading;
			return;
		}
	}
	m_state = StateType_Failed;
}

// the download finished: done (2) with the clip, or 3 without
void NetClipInFile::Update()
{
	if (m_state != StateType_Failed && m_state == StateType_Downloading)
	{
		const unsigned char flags = m_download.m_flags;
		if ((flags & kDownload_Failed) != 0)
		{
			m_state = StateType_Failed;
			return;
		}
		if ((flags & kDownload_Failed) != 0 || (flags & kDownload_Busy) == 0)
		{
			m_state = static_cast<StateType>(((~flags & kDownload_Done) | 8) >> 2);
		}
	}
}

bool NetClipInFile::IsBusy() const
{
	return m_state != StateType_Failed && m_state == StateType_Downloading;
}

bool NetClipInFile::HasFailed() const
{
	if (m_state == StateType_Failed)
	{
		return true;
	}
	return false;
}

bool NetClipInFile::IsDone() const
{
	if (m_state != StateType_Failed && m_state == StateType_Done)
	{
		return true;
	}
	return false;
}

// the bytes downloaded, none until done
unsigned int NetClipInFile::GetSize() const
{
	const unsigned char flags = m_download.m_flags;
	if ((flags & kDownload_Failed) == 0 && (flags & kDownload_Done) != 0)
	{
		return m_download.m_read;
	}
	return 0;
}

// the UGC file asked for (the handle in EAX, the download in EDI)
void SumoNet::NetClipInFile::Start(const unsigned long long* handle, void* buffer, unsigned int size)
{
	if (*handle != k_UGCHandleInvalid && SteamRemoteStorage() != 0)
	{
		const SteamAPICall_t call = SteamRemoteStorage()->UGCDownload(*handle, 0);
		if (call != 0)
		{
			m_result.Set(call, this, &SumoNet::NetClipInFile::OnDownloaded);
			m_flags = (m_flags & ~kDownload_Failed) | kDownload_Busy;
			m_pBuffer = buffer;
			m_bufferSize = size;
			return;
		}
	}
	m_flags |= kDownload_Failed;
}

// the file read into the buffer when it fits
void SumoNet::NetClipInFile::OnDownloaded(RemoteStorageDownloadUGCResult_t* result, bool ioFailure)
{
	if (!ioFailure && result->m_eResult == k_EResultOK && result->m_nSizeInBytes <= static_cast<int>(m_bufferSize) &&
		SteamRemoteStorage() != 0)
	{
		if (SteamRemoteStorage()->UGCRead(result->m_hFile, m_pBuffer, result->m_nSizeInBytes, 0) != result->m_nSizeInBytes)
		{
			return;
		}
		m_flags = (m_flags & ~kDownload_Busy) | kDownload_Done;
		m_read = result->m_nSizeInBytes;
		return;
	}
	m_flags = (m_flags & ~kDownload_Busy) | kDownload_Failed;
}

void SumoToolFree(void* memory)
{
	SumoToolGlobalFree(memory, 0);
}

// the players array element: only its character (NetCharacter()) is set
SumoNet::NetLocalPlayer::NetLocalPlayer()
{
}
