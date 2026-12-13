#include "SystemSaveGame_Platform.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/MemoryCard/Common/SaveGameErrorHashes.h"
#include "steam_api.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardBuffer.h"
#include "Libraries/Race/Source/SartTestHooks.h"

// the running command kept as the previous one and cleared (the argument is not used)
void SaveGameFileSystem::SaveGame_StateWaitForDeviceSelect(int)
{
	m_previousCommand = m_command;
	m_command = kState_Idle;
}

void SaveGameFileSystem::SetDeviceDisconnected()
{
	m_deviceOpen = 0;
}

bool SaveGameFileSystem::Command_SelectMediaLoad(bool)
{
	m_previousCommand = m_command;
	m_command = kState_Idle;
	return 0;
}

void SaveGameFileSystem::CloseDevice()
{
	m_deviceOpen = 0;
	m_unknownB = 0;
}

// the save cycle stepped: the first call only arms it; the next makes the current slot
// the previous one and takes the pending one
bool SaveGameFileSystem::SaveGame_OpenDevice()
{
	if (m_deviceOpen == 0)
	{
		m_deviceOpen = 1;
		return 0;
	}
	m_previousCommand = m_command;
	m_command = m_operation;
	m_deviceOpen = 0;
	return 0;
}

// the Steam cloud must have room for the whole save file (the buffer's allocated size):
// no cloud storage, or too little of the quota free
int SaveGameFileSystem::CheckFreeSpace()
{
	int result = HASH_ERROR_OK;
	int total = 0;
	int available = 0;
	if (SteamRemoteStorage() != 0)
	{
		SteamRemoteStorage()->GetQuota(&total, &available);
		if (available < static_cast<int>(m_pSaveBuffer->allocSize))
		{
			return HASH_ERROR_NOT_ENOUGH_SPACE;
		}
	}
	else
	{
		return HASH_ERROR_CONTENT_CREATE_INVALID_DEVICE;
	}
	return result;
}

// the only detail the PC has is the save file name of the current language; every other detail is empty
SlStringT<char> SaveGameFileSystem::GetSaveDetail(SaveDetail detail)
{
	if (detail != 0)
	{
		return SlStringT<char>(static_cast<const char*>(0));
	}
	const SlStringT<char> text(SeMemoryCardManager::GetSaveDetail());
	return text;
}

// Without the save file in the Steam cloud the command fails: an error message (HASH_ERROR_NO_VT3_SAVE) for 180 and the
// error state. Returns whether the file exists.
bool SaveGameFileSystem::Command_CheckSaveFileExists()
{
	bool exists;
	{
		const SlStringT<char> name = GetSaveDetail(SaveDetail_FileName);
		const char* const file = name.AsChar();
		exists = SteamRemoteStorage() != 0 && SteamRemoteStorage()->FileExists(file);
	}
	if (!exists)
	{
		m_errorShown = 1;
		m_unknownB = 0;
		m_message = HASH_ERROR_NO_VT3_SAVE;
		m_messageTime = 180;
		m_saveChecksum = -1;
		m_previousCommand = m_command;
		m_command = kState_Error;
	}
	return exists;
}

// The save file removed from the Steam cloud; the device closes and the outcome is shown as a message for 180.
void SaveGameFileSystem::DeleteSaveFile()
{
	// not in the original: a test run (SartTestHooks.h) never touches the player's save in the Steam cloud
	const bool deleted = !SartTestHooks::AutoTitle() && SteamRemoteStorage() != 0 && SteamRemoteStorage()->FileDelete(GetSaveDetail(SaveDetail_FileName).AsChar());
	CloseDevice();
	SetDeviceDisconnected();
	m_errorShown = 1;
	m_unknownB = 0;
	m_messageTime = 180;
	m_saveChecksum = -1;
	m_previousCommand = m_command;
	m_command = kState_Error;
	if (deleted)
	{
		m_message = HASH_ERROR_DELETE_SUCCESS;
	}
	else
	{
		m_message = HASH_ERROR_DELETE_FAILED;
	}
}

void SaveGameFileSystem::SaveGame_LoadData()
{
	if (m_deviceOpen == 0)
	{
		m_deviceOpen = 1;
		const int size = static_cast<int>(m_pSaveBuffer->allocSize);
		m_unknownB = 0;
		if (SteamRemoteStorage() != 0)
		{
			ISteamRemoteStorage* const storage = SteamRemoteStorage();
			bool failed;
			{
				const SlStringT<char> name = GetSaveDetail(SaveDetail_FileName);
				failed = storage->FileRead(name.AsChar(), m_pSaveBuffer->memory, size) != size;
			}
			if (failed)
			{
				SetErrorState(HASH_ERROR_READFILE_UNKNOWN, true);
				RestoreProfile();
				return;
			}
			const unsigned int check = VerifySaveFile(size);
			if (check != HASH_ERROR_OK)
			{
				RestoreProfile();
				SetErrorState(check, true);
				return;
			}
		}
		else
		{
			SetErrorState(HASH_ERROR_READFILE_UNKNOWN, true);
			RestoreProfile();
			return;
		}
	}
	else
	{
		if (m_userSignedIn == 0)
		{
			return;
		}
		m_previousCommand = m_command;
		m_command = kState_Idle;
	}
	m_unknownB = 1;
}

// SaveGame_SaveData, the save step: the first call keeps the buffer's checksum and writes the whole buffer (its
// allocated size) to the Steam cloud, opening the device when that worked; a missing cloud
// (HASH_ERROR_WRITEFILE_UNKNOWN) or a failed write (HASH_ERROR_WRITEFILE_BYTES_WRITTEN) is reported with the device
// closed. Later calls (while the user is signed in) close the device and end the command.
bool SaveGameFileSystem::SaveGame_SaveData()
{
	if (m_deviceOpen == 0)
	{
		SeMemoryCardBuffer* const buffer = m_pSaveBuffer;
		m_saveChecksum = static_cast<int>(SaveBufferChecksum(buffer));
		const int size = static_cast<int>(buffer->allocSize);
		m_unknownB = 1;
		unsigned int message;
		if (SteamRemoteStorage() != 0)
		{
			ISteamRemoteStorage* const storage = SteamRemoteStorage();
			bool written;
			{
				const SlStringT<char> name = GetSaveDetail(SaveDetail_FileName);
				// not in the original: a test run (SartTestHooks.h) never writes the player's save to the Steam cloud;
				// the save goes on as if written
				written = SartTestHooks::AutoTitle() || storage->FileWrite(name.AsChar(), m_pSaveBuffer->memory, size);
			}
			if (written)
			{
				m_deviceOpen = 1;
				return true;
			}
			message = HASH_ERROR_WRITEFILE_BYTES_WRITTEN;
		}
		else
		{
			message = HASH_ERROR_WRITEFILE_UNKNOWN;
		}
		SetErrorState(message, true);
	}
	else if (m_userSignedIn != 0)
	{
		CloseDevice();
		m_deviceOpen = 0;
		m_unknownB = 0;
		m_previousCommand = m_command;
		m_command = kState_Idle;
	}
	return false;
}

void SaveGameFileSystem::SetOpenDeviceMode(int)
{
}

// 0x0046F120 folded on PC with SaveGameFileSystem::Command_SelectMediaLoad
bool SaveGameFileSystem::Command_SelectMediaSave(bool)
{
	m_previousCommand = m_command;
	m_command = kState_Idle;
	return 0;
}
