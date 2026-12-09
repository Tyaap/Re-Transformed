// The platform independent save game state machine. A command (create / save / load / delete a
// profile ...) checks that a user is signed in, prepares the buffers and moves the
// state (the previous one is kept) to "start the file operation" (1) with the
// operation to do; Update runs the state's handler (virtual functions of the platform
// class). Failures go to the error state (9) with a message id and a time.
// The message ids are hashes of the message text.
#include "System_SaveGameCommon.h"
#include "SaveGameErrorHashes.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "SeMemoryCardManager.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "SaveGameCommandHashes.h"

void SaveGameFileSystemCommon::ChangeState(unsigned int state)
{
	m_previousCommand = m_command;
	m_command = state;
}

void SaveGameFileSystemCommon::ChangeState(unsigned int state, unsigned int operation, unsigned int step)
{
	m_previousCommand = m_command;
	m_command = state;
	m_operation = operation;
	m_operationStep = step;
}

void SaveGameFileSystemCommon::Command_CheckUserSignIn()
{
	m_haveSave = m_enabled;
}

void SaveGameFileSystemCommon::ResetSystemState()
{
	m_unknown7 = 0;
	m_profileOk = 0;
	m_lastError = 0;
	m_pendingOperation = 0;
	m_haveSave = 1;
	m_saveChecksum = -1;
	m_command = kState_Idle;
}

int SaveGameFileSystemCommon::Update()
{
	if (m_started == 0)
	{
		m_started = 1;
	}

	const int state = m_command;
	int result = 1;
	if (m_enabled != 0)
	{
		switch (state)
		{
		case kState_Idle:
			SaveGame_PowerUnlock();
			result = 0;
			break;
		case kState_StartOperation:
			SaveGame_PowerLock();
			SaveGame_OpenDevice();
			break;
		case kState_Load:
			SaveGame_PowerLock();
			SaveGame_LoadData();
			break;
		case kState_Save:
			SaveGame_PowerLock();
			SaveGame_SaveData();
			break;
		case kState_Delete:
			SaveGame_PowerLock();
			DeleteSaveFile();
			break;
		case kState_SelectDeviceForce:
			SaveGame_StateWaitForDeviceSelect(1);
			break;
		case kState_SelectDevice:
			SaveGame_StateWaitForDeviceSelect(0);
			break;
		case kState_CheckSignin:
			result = SaveGame_StateCheckSignin();
			break;
		case kState_Error:
			SaveGame_PowerUnlock();
			if (m_errorShown == 0)
			{
				ChangeState(kState_Idle);
			}
			result = -1;
			break;
		case kState_Format:
			SaveGame_FormatCard();
			break;
		case kState_Verify:
			SaveGame_VerifySave();
			break;
		case kState_FreeUpSpace:
			SaveGame_DeleteFreeSpace();
			break;
		case kState_Repair:
			SaveGame_PowerLock();
			SaveGame_Repair();
			break;
		case kState_CheckFreeSpace:
			SaveGame_PowerLock();
			SaveGame_CheckFreeSpace();
			break;
		case kState_DeleteSpaceFromSystemOS:
			SaveGame_DeleteSpaceFromSystemOS();
			break;
		case kState_WaitDeleteSpaceFromSystemOS:
			SaveGame_WaitForDeleteSpaceFromSystemOS();
			break;
		default:
			break;
		}
	}
	else
	{
		if (state == kState_CheckSignin)
		{
			result = SaveGame_StateCheckSignin();
		}
		else if (state == kState_WaitSaveFileExists)
		{
			WaitForSaveFileExists();
			result = -1;
		}
		else
		{
			result = -1;
		}
	}

	if (m_enabled != 0)
	{
		const int now = m_command;
		m_idle = (now == kState_Idle || now == kState_Error);
	}

	if (result == 1)
	{
		m_result = kResult_Busy;
		return result;
	}
	m_result = result != -1 ? kResult_Done : kResult_Failed;
	return result;
}

int SaveGameFileSystemCommon::SaveGame_StateCheckSignin()
{
	ChangeState(kState_Idle);
	return 0;
}

void SaveGameFileSystemCommon::Command_Repair()
{
	if (m_userSignedIn == 0)
	{
		SetErrorState(HASH_ERROR_SAVE_NO_DEVICE_SELECTED, true);
		return;
	}
	ChangeState(kState_Repair, 0, 0);
}

void SaveGameFileSystemCommon::Command_CreateProfile()
{
	if (m_userSignedIn == 0)
	{
		SetErrorState(HASH_ERROR_SAVE_NO_DEVICE_SELECTED, true);
		return;
	}

	const unsigned int check = static_cast<unsigned int>(CheckFreeSpace());
	if (check == HASH_ERROR_OK)
	{
		SetOpenDeviceMode(0);
		RestoreProfile();
		ChangeState(kState_StartOperation, kState_Save, 0);
	}
	else
	{
		SetErrorState(check, true);
	}
}

// a failed check: optionally drop what was prepared, show the message; two of the messages mean
// the profile is not usable
void SaveGameFileSystemCommon::SetErrorState(unsigned int message, bool closeDevice)
{
	if (closeDevice)
	{
		CloseDevice();
		SetDeviceDisconnected();
	}
	m_errorShown = 1;
	m_unknownB = 0;
	m_message = message;
	m_messageTime = 180;
	m_saveChecksum = -1;
	ChangeState(kState_Error);
	if (message == HASH_ERROR_DEVICE_REMOVED_SAVE || message == HASH_ERROR_DEVICE_REMOVED_LOAD)
	{
		m_profileOk = 0;
	}
}

void SaveGameFileSystemCommon::Command_CheckFreeSpace()
{
	const unsigned int check = static_cast<unsigned int>(CheckFreeSpace());
	if (check != HASH_ERROR_OK)
	{
		SetErrorState(check, true);
		m_result = kResult_Failed;
	}
	else
	{
		m_result = kResult_Done;
	}
}

void SaveGameFileSystemCommon::Command_SaveProfile()
{
	if (m_userSignedIn == 0)
	{
		SetErrorState(HASH_ERROR_SAVE_NO_DEVICE_SELECTED, true);
		return;
	}
	SetOpenDeviceMode(0);
	ChangeState(kState_StartOperation, kState_Save, 0);
}

void SaveGameFileSystemCommon::Command_DeleteProfile()
{
	if (m_userSignedIn == 0)
	{
		SetErrorState(HASH_ERROR_SAVE_NO_DEVICE_SELECTED, true);
		return;
	}
	ChangeState(kState_Delete, 0, 0);
}

void SaveGameFileSystemCommon::Command_DeleteFreeUpSpace()
{
	if (m_userSignedIn == 0)
	{
		SetErrorState(HASH_ERROR_SAVE_NO_DEVICE_SELECTED, true);
		return;
	}
	ChangeState(kState_FreeUpSpace, 0, 0);
}

void SaveGameFileSystemCommon::Command_LoadProfile()
{
	if (m_userSignedIn == 0)
	{
		SetErrorState(HASH_ERROR_LOAD_NO_DEVICE_SELECTED, true);
		return;
	}
	SetOpenDeviceMode(1);
	ChangeState(kState_StartOperation, kState_Load, 0);
}

void SaveGameFileSystemCommon::Command_AsyncCheckFreeSpace()
{
	if (m_userSignedIn == 0)
	{
		SetErrorState(HASH_ERROR_LOAD_NO_DEVICE_SELECTED, true);
		return;
	}
	SetOpenDeviceMode(1);
	ChangeState(kState_StartOperation, kState_CheckFreeSpace, 0);
}

void SaveGameFileSystemCommon::Command_VerifyProfileTime()
{
	if (!VerifySaveIsCurrent(0))
	{
		SetErrorState(HASH_ERROR_GET_FILE_TIME, false);
		return;
	}
	ChangeState(kState_Idle);
}

// Forcing the media selection closes the device and marks it disconnected,
// so that the next access selects it again.
void SaveGameFileSystemCommon::Command_ForceSelectMedia()
{
	CloseDevice();
	SetDeviceDisconnected();
}

// the save buffer made ready again
void SaveGameFileSystemCommon::RestoreProfile()
{
	PrepareSaveBuffer(m_pSaveBuffer);
}

// the save buffer's allocation freed and its pointers cleared
void SaveGameFileSystemCommon::FreeSaveBuffer()
{
	SeMemoryCardBuffer* const buffer = m_pSaveBuffer;
	if (buffer->memory != 0)
	{
		delete[] buffer->memory;
	}
	buffer->gameData = 0;
	buffer->memory = 0;
	buffer->header = 0;
	buffer->fileData = 0;
}

// the loaded save file checked: its size, the data size in its header, its version (2) and its
// checksum; HASH_ERROR_OK or the message of what is wrong
unsigned int SaveGameFileSystemCommon::VerifySaveFile(unsigned int size)
{
	const SeMemoryCardBuffer* const buffer = m_pSaveBuffer;
	if (size != buffer->allocSize || buffer->header[3] != buffer->dataSize)
	{
		return HASH_ERROR_READFILE_BYTES_READ;
	}
	if (buffer->header[1] != 2)
	{
		return HASH_ERROR_READFILE_BAD_VERSION_NUMBER;
	}
	return SaveBufferChecksum(buffer) == buffer->header[0] ? HASH_ERROR_OK : HASH_ERROR_READFILE_BAD_CHECKSUM;
}

// A new save buffer for the save: the file is the data and a header of 16 bytes, its allocation
// in whole 0x800 byte blocks.
void SaveGameFileSystemCommon::SetSave(SeMemoryCardSave* save)
{
	if (m_pSaveBuffer != 0)
	{
		MemFree(m_pSaveBuffer);
		m_pSaveBuffer = 0;
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	SeMemoryCardBuffer* const buffer = static_cast<SeMemoryCardBuffer*>(g_pGlobalAllocator->Alloc(sizeof(SeMemoryCardBuffer), 4, 0, 0));
	if (buffer != 0)
	{
		buffer->memory = 0;
		buffer->header = 0;
		buffer->fileData = 0;
		buffer->gameData = 0;
		buffer->dataSize = 0;
		buffer->fileSize = 0;
		buffer->allocSize = 0;
	}
	m_pSaveBuffer = buffer;
	const unsigned int size = save->GetSaveDataSize();
	if (size > 0)
	{
		m_pSaveBuffer->dataSize = size;
	}
	m_pSaveBuffer->fileSize = m_pSaveBuffer->dataSize + 16;
	m_pSaveBuffer->allocSize = (m_pSaveBuffer->fileSize + 0x7FF) & 0xFFFFF800;
}

// A command (its hashed name) starts the work it stands for.
void SaveGameFileSystemCommon::SetCmd(unsigned int command)
{
	m_result = kResult_Busy;
	m_errorShown = 0;
	switch (command)
	{
	case DESC_Command_CheckSaveFileExists: Command_CheckSaveFileExists(); break;
	case DESC_Command_LoadProfile: Command_LoadProfile(); break;
	case DESC_Command_SelectMediaLoad: Command_SelectMediaLoad(true); break;
	case DESC_Command_SaveProfile: Command_SaveProfile(); break;
	case DESC_Command_AsyncCheckFreeSpaceA:
	case DESC_Command_AsyncCheckFreeSpaceB: Command_AsyncCheckFreeSpace(); break;
	case DESC_Command_CreateProfile: Command_CreateProfile(); break;
	case DESC_Command_RecheckUserSignIn: Command_RecheckUserSignIn(); break;
	case DESC_Command_Format:
		ChangeState(kState_StartOperation);
		m_operation = kState_Format;
		m_operationStep = 0;
		break;
	case DESC_Command_SelectMediaSave: Command_SelectMediaSave(false); break;
	case DESC_Command_ContinueWithoutSaving: SetErrorState(HASH_ERROR_FORCE_AUTOSAVE_OFF, true); break;
	case DESC_Command_DeleteFreeUpSpace: Command_DeleteFreeUpSpace(); break;
	case DESC_Command_ForceSelectMedia: Command_ForceSelectMedia(); break;
	case DESC_Command_CheckUserSignIn: Command_CheckUserSignIn(); break;
	case DESC_Command_VerifyProfileTime: Command_VerifyProfileTime(); break;
	case DESC_Command_Repair: Command_Repair(); break;
	case DESC_Command_DeleteProfile: Command_DeleteProfile(); break;
	case DESC_Command_CheckFreeSpace: Command_CheckFreeSpace(); break;
	}
}

unsigned int SaveGameFileSystemCommon::SaveGame_FormatCard()
{
	return HASH_ERROR_OK;
}

void SaveGameFileSystemCommon::PlatformInitialise()
{
}
