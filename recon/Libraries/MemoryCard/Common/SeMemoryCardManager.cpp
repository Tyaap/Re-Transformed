#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/MemoryCard/Common/System_SaveGameCommon.h"
#include "SeCore/Common/SeAttribute.h"
#include "SaveGameErrorHashes.h"
#include <vector>
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "SeMemoryCardBuffer.h"
#include <string.h>
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "LoadSaveErrorHash.h"  // this file's uLoadSaveEnumToErrorHash
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

namespace
{
	const int kDialogResult_None = -2;
	const int kDialogResult_Cancelled = -1;

	// SaveGameFileSystemCommon::SetCmd commands (hashed names)
	const unsigned int kCommand_ForceSelectMedia = 0x718D764E;
	const unsigned int kCommand_SelectMediaLoad = 0x27471F0C;
	const unsigned int kCommand_SelectMediaSave = 0x4DCF8C97;  // the select-media-save command.
	const unsigned int kCommand_CheckSaveFileExists = 0x5E216227;
	const unsigned int kCommand_CreateProfile = 0x2835F172;
	const unsigned int kCommand_SaveProfile = 0x0B6D395D;
	const unsigned int kCommand_LoadProfile = 0x2D3C67E9;
	const unsigned int kCommand_DeleteProfile = 0xD803FEB3;
	const unsigned int kCommand_VerifyProfileTime = 0x940A8FDF;
	const unsigned int kCommand_ContinueWithoutSaving = 0x57A36CB2;

	enum SaveFlow
	{
		kSaveFlow_None,
		kSaveFlow_SignIn,
		kSaveFlow_DeviceRemovedCheck,
		kSaveFlow_DeviceRemovedCheckCallDialog,
		kSaveFlow_DeviceRemovedCheckResult,
		kSaveFlow_DeviceSelect,
		kSaveFlow_DeviceSelectResult,
		kSaveFlow_DataDeviceError,
		kSaveFlow_DataDeviceResult,
		kSaveFlow_ContinueWithOutSavingCallDialog,
		kSaveFlow_ContinueWithOutSavingResult,
		kSaveFlow_DataValidityCheck,
		kSaveFlow_DataValidityCheckResult,
		kSaveFlow_DataValidityError,
		kSaveFlow_DataValidityErrorResult,
		kSaveFlow_DataTimeCheck = 0x10,
		kSaveFlow_DataTimeCheckResult,
		kSaveFlow_SaveData,
		kSaveFlow_SaveDataResult,
		kSaveFlow_SaveDataSuccess,
		kSaveFlow_SaveDataError,
		kSaveFlow_DataDelete = 0x1D,
		kSaveFlow_DataDeleteResult,
		kSaveFlow_DataFileTimeError,
		kSaveFlow_DataFileTimeErrorResult,
		kSaveFlow_DataConfirmOverwrite,
		kSaveFlow_Complete,
		kSaveFlow_Failed_ContinueWithoutSaving,
		kSaveFlow_Failed_DeviceError
	};

	enum LoadFlow
	{
		kLoadFlow_None,
		kLoadFlow_SignIn,
		kLoadFlow_DeviceRemovedCheck = 3,
		kLoadFlow_DeviceRemovedCheckResult,
		kLoadFlow_DeviceSelect,
		kLoadFlow_DeviceSelectResult,
		kLoadFlow_DataDeviceError,
		kLoadFlow_DataDeviceCallDialog,
		kLoadFlow_DataDeviceErrorResult,
		kLoadFlow_ContinueWithoutLoadingCallDialog,
		kLoadFlow_ContinueWithoutLoadingResult,
		kLoadFlow_DataValidityCheck = 0xE,
		kLoadFlow_DataValidityCheckResult,
		kLoadFlow_LoadDataCheckError,
		kLoadFlow_LoadDataCheckErrorResult,
		kLoadFlow_LoadDataCreate,
		kLoadFlow_LoadDataCreateResult,
		kLoadFlow_LoadDataCreateError = 0x20,
		kLoadFlow_LoadDataCreateErrorCallDialog,
		kLoadFlow_LoadDataCreateErrorResult,
		kLoadFlow_LoadData,
		kLoadFlow_LoadDataResult,
		kLoadFlow_LoadDataError,
		kLoadFlow_LoadDataErrorResult,
		kLoadFlow_LoadDataSuccess,
		kLoadFlow_DataDelete,
		kLoadFlow_DataDeleteResult,
		kLoadFlow_Complete = 0x2C,
		kLoadFlow_Failed_ContinueWithoutSaving,
		kLoadFlow_Failed_DeviceError,
		kLoadFlow_Failed_DataError
	};
}

SE_RTTI* SeMemoryCardManager::GetSE_RTTI() const
{
	return &SeMemoryCardManager::m_SE_RTTI;
}

SE_RTTI* SeMemoryCardManager::GetSE_RTTIPtr() const
{
	return &SeMemoryCardManager::m_SE_RTTI;
}

SeManagerBase* SeMemoryCardManager::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeMemoryCardManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeMemoryCardManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeMemoryCardManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeMemoryCardManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Utils";
}

int SeMemoryCardManager::OnReset()
{
	m_state = kState_Idle;
	m_busyTime = 0.0f;
	m_saveStep = kSaveFlow_None;
	m_loadStep = kLoadFlow_None;
	m_dialog = kDIALOG_NONE;
	m_dialogResult = kDialogResult_None;
	return 1;
}

unsigned int SeMemoryCardManager::GetFreeSpaceRequiredKB()
{
	return m_fileSystem.GetFreeSpaceRequiredKB();
}

// GetErrorDialog maps the hashed name of the save system's current error to the dialog
// that reports it (0: none).
int SeMemoryCardManager::GetErrorDialog()
{
	switch (m_fileSystem.m_message)
	{
	case HASH_ERROR_DELETE_SUCCESS:
		return kDIALOG_DELETE_SUCCESS;
	case 0x09EAA31C:
		return kDIALOG_WARN_DEVICE_REMOVED;
	case HASH_ERROR_CONTENT_CREATE_FAILED:
		return kDIALOG_LOAD_CORRUPT_SAVE;
	case HASH_ERROR_WRITEFILE_OPEN_DEVICE_FAILED:
		return kDIALOG_LOAD_NO_MEMORY_STICK;
	case HASH_ERROR_LOAD_NO_DEVICE_SELECTED:
		return kDIALOG_LOAD_NO_MEMORY_STICK;
	case HASH_ERROR_CONTENT_CREATE_FILE_CORRUPT:
		return kDIALOG_LOAD_CORRUPT_SAVE;
	case 0x71B25EBC:
		return kDIALOG_DEVICE_ERROR_LOAD;
	case 0x742CDB85:
		return kDIALOG_LOAD_CORRUPT_SAVE;
	case HASH_ERROR_NOT_ENOUGH_SPACE:
		return kDIALOG_NOT_ENOUGH_SPACE;
	case HASH_ERROR_DELETE_FAILED:
		return kDIALOG_DELETE_ERROR;
	case 0x920E95D2:
		return kDIALOG_DEVICE_ERROR;
	case 0x93D2A880:
		return kDIALOG_WARN_DEVICE_REMOVED_LOAD;
	case HASH_ERROR_GET_FILE_TIME:
		return kDIALOG_SAVE_NOT_CURRENT;
	case 0xA3406018:
		return kDIALOG_LOAD_CORRUPT_SAVE;
	case HASH_ERROR_READFILE_BAD_VERSION_NUMBER:
		return kDIALOG_LOAD_CORRUPT_SAVE;
	case 0xC8DCB948:
		return kDIALOG_SAVE_CORRUPT_SAVE;
	case HASH_ERROR_READFILE_BAD_CHECKSUM:
		return kDIALOG_LOAD_CORRUPT_SAVE;
	case HASH_ERROR_READFILE_BYTES_READ:
		return kDIALOG_LOAD_CORRUPT_SAVE;
	case HASH_ERROR_READFILE_OPEN_DEVICE_FAILED:
		return kDIALOG_LOAD_NO_MEMORY_STICK;
	case HASH_ERROR_READFILE_UNKNOWN:
		return kDIALOG_LOAD_CORRUPT_SAVE;
	case HASH_ERROR_NO_VT3_SAVE:
		return kDIALOG_LOAD_NO_SAVE;
	case HASH_ERROR_SAVE_NO_DEVICE_SELECTED:
		return kDIALOG_LOAD_NO_MEMORY_STICK;
	default:
		return kDIALOG_NONE;
	}
}

// The manager holds the save game file system as a member, destroyed with it.
SeMemoryCardManager::~SeMemoryCardManager()
{
}

// the manager's platform event handler does nothing (the PC copy is the
// empty function).
void Platform_EventCallbackFunc(int, void*, void*)
{
}

int SeMemoryCardManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	SumoPlatform* const platform = SumoPlatform::GetInstance();
	platform->AddEventListener(&Platform_EventCallbackFunc, 0);
	return 1;
}

// SoftResetInterface: a soft reset abandons the operation under way (taking down the saving
// message), frees the transfer buffer (SaveGameFileSystemCommon::FreeSaveBuffer, inlined) and
// answers whether there was one.
int SeMemoryCardManager::SoftReset()
{
	if (m_fileSystem.m_idle)
	{
		if (const SeMemoryCardHideMessageFn hide = m_pHideMessage)
		{
			hide(uLoadSaveEnumToErrorHash[kDIALOG_NOW_SAVING], m_pMessageUser);
		}
		m_state = kState_Idle;
		SeMemoryCardBuffer* const buffer = m_fileSystem.m_pSaveBuffer;
		if (buffer->memory != 0)
		{
			delete[] buffer->memory;
		}
		buffer->gameData = 0;
		buffer->memory = 0;
		buffer->header = 0;
		buffer->fileData = 0;
		return 1;
	}
	return 0;
}

// nothing to do while idle on the PC (the call goes to the shared empty function 0x0075B850)
void SeMemoryCardManager::UpdateIdle()
{
}

void SeMemoryCardManager::OnUpdate()
{
	if (m_terminating != 0 || g_bExitGameRequestReceived != 0)
	{
		return;
	}
	m_fileSystem.Update();
	if (m_busyTime > 0.0f)
	{
		UpdateBusyTimer(SeClockManager::ms_pSE_RTTI_SINGLETON->m_time);
		return;
	}
	switch (m_state)
	{
	case kState_Idle:
		UpdateIdle();
		break;
	case kState_Save:
		UpdateSaveFlow();
		break;
	case kState_Load:
		UpdateLoadFlow();
		break;
	case kState_SaveDialog:
		if (m_dialogResult == kDialogResult_Cancelled)
		{
			m_state = kState_Cancelled;
		}
		else if (m_dialogResult != kDialogResult_None)
		{
			m_state = kState_Save;
		}
		break;
	case kState_LoadDialog:
		if (m_dialogResult == kDialogResult_Cancelled)
		{
			m_state = kState_Cancelled;
		}
		else if (m_dialogResult != kDialogResult_None)
		{
			m_state = kState_Load;
		}
		break;
	case kState_LoadCommand:
		if (m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done || m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Failed)
		{
			m_state = kState_Load;
		}
		break;
	case kState_SaveCommand:
		if (m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done || m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Failed)
		{
			m_state = kState_Save;
		}
		break;
	}
}

void SeMemoryCardManager::StartAutoLoad()
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->AddListener(this);
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_configuredDemo == 0 && m_pSave != 0)
	{
		const int size = m_pSave->GetSaveDataSize();
		void* const data = m_pSave->GetSaveDataPtr();
		m_fileSystem.m_pSaveBuffer->gameData = data;
		m_fileSystem.m_pSaveBuffer->dataSize = size;
		m_dialogResult = kDialogResult_None;
		m_state = kState_Load;
		m_loadStep = kLoadFlow_SignIn;
	}
}

void SeMemoryCardManager::StartAutoSave()
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->AddListener(this);
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_configuredDemo == 0 && m_fileSystem.m_haveSave
		&& m_state == kState_Idle && m_pSave != 0)
	{
		m_fileSystem.m_refreshSave = true;
		const int size = m_pSave->GetSaveDataSize();
		void* const data = m_pSave->GetSaveDataPtr();
		if (m_fileSystem.m_refreshSave)
		{
			m_fileSystem.m_pSaveBuffer->gameData = data;
			m_fileSystem.m_pSaveBuffer->dataSize = size;
			m_fileSystem.m_refreshSave = false;
		}
		m_dialogResult = kDialogResult_None;
		m_state = kState_Save;
		m_saveStep = kSaveFlow_SignIn;
	}
}

void SeMemoryCardManager::SetDialogResult(int result)
{
	m_dialogResult = result;
}

void SeMemoryCardManager::UpdateBusyTimer(float frameTime)
{
	m_busyTime -= frameTime;
	if (m_busyTime < 0.0f)
	{
		m_busyTime = 0.0f;
	}
}

int SeMemoryCardManager::OnTerminate()
{
	m_terminating = 1;
	m_fileSystem.Update();
	return m_fileSystem.m_result != SaveGameFileSystemCommon::kResult_Busy;
}

void SeMemoryCardManager::ShowDialog(int dialog, int wait)
{
	if (wait != 0)
	{
		if (m_state == kState_Save)
		{
			m_state = kState_SaveDialog;
		}
		else if (m_state == kState_Load)
		{
			m_state = kState_LoadDialog;
		}
		m_dialog = dialog;
	}
	if (const SeMemoryCardShowMessageFn show = m_pShowMessage)
	{
		show(uLoadSaveEnumToErrorHash[dialog], m_pMessageUser, 0);
	}
}

void SeMemoryCardManager::HideDialog(int dialog)
{
	if (const SeMemoryCardHideMessageFn hide = m_pHideMessage)
	{
		hide(uLoadSaveEnumToErrorHash[dialog], m_pMessageUser);
	}
}

void SeMemoryCardManager::IssueCommand(unsigned int command)
{
	m_fileSystem.SetCmd(command);
	if (m_state == kState_Save)
	{
		m_state = kState_SaveCommand;
	}
	else if (m_state == kState_Load)
	{
		m_state = kState_LoadCommand;
	}
}

// the save's file name and the texts shown with it, by language
struct SeMemoryCardSaveDetail
{
	int language;
	const char* fileName;
	const char* title;
	const char* subtitle;
	const char* description;
};
SeMemoryCardSaveDetail g_SeMemoryCardManager_saveDetails[6] = {
	{ 1, "ast_save.bin", "Sonic & All-Stars Racing Transformed", "Save Data", "Sonic & All-Stars Racing Transformed game progress" },
	{ 2, "ast_save.bin", "Sonic & All-Stars Racing Transformed", "Save Data", "Sonic & All-Stars Racing Transformed game progress" },
	{ 3, "ast_save.bin", "Sonic & All-Stars Racing Transformed", "Sauvegarde", "Sonic & All-Stars Racing Transformed - Sauvegarde" },
	{ 5, "ast_save.bin", "Sonic & All-Stars Racing Transformed", "Dati di salvataggio", "Sonic & All-Stars Racing Transformed Dati di salvataggio" },
	{ 4, "ast_save.bin", "Sonic & All-Stars Racing Transformed", "Speicherdaten", "Sonic & All-Stars Racing Transformed Speicherdaten" },
	{ 6, "ast_save.bin", "Sonic & All-Stars Racing Transformed", "Datos guardados", "Sonic & All-Stars Racing Transformed Datos guardados" }
};     // 0x00BC09F0

const char* SeMemoryCardManager::GetSaveDetail()
{
	const int language = SumoPlatform::GetInstance()->m_language;
	for (int i = 0; i < 6; ++i)
	{
		if (g_SeMemoryCardManager_saveDetails[i].language == language)
		{
			return g_SeMemoryCardManager_saveDetails[i].fileName;
		}
	}
	SlDebugPrintfNoLevel("\n SeMemoryCardManager::GetSaveDetail:  Language not found returning the default english \n");
	return g_SeMemoryCardManager_saveDetails[0].fileName;
}

// The save file: a 0x10-byte header, then the game's data. Each checksum is the plain sum of
// 32-bit words: header[2] over the data, header[0] over everything after it.

void PrepareSaveBuffer(SeMemoryCardBuffer* buffer)
{
	buffer->header[0] = 0;
	buffer->header[1] = 2;
	buffer->header[2] = 0;
	buffer->header[3] = buffer->dataSize;
	memcpy(buffer->fileData, buffer->gameData, buffer->dataSize);
	const unsigned int* const data = buffer->fileData;
	const unsigned int count = buffer->header[3] >> 2;
	unsigned int sum = 0;
	for (unsigned int i = 0; i < count; ++i)
	{
		sum += data[i];
	}
	buffer->header[2] = sum;
	buffer->header[0] = SaveBufferChecksum(buffer);
}

unsigned int SaveBufferChecksum(const SeMemoryCardBuffer* buffer)
{
	const unsigned int* const file = buffer->header;
	const unsigned int count = (file[3] >> 2) + 4;
	unsigned int sum = 0;
	for (unsigned int i = 1; i < count; ++i)
	{
		sum += file[i];
	}
	return sum;
}

void SeMemoryCardManager::UpdateSaveFlow()
{
	SeMemoryCardManager* const manager = ms_pSE_RTTI_SINGLETON;
	int& step = manager->m_saveStep;
	int result;
	switch (step)
	{
	case kSaveFlow_None:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_None \n");
		manager->m_state = kState_Idle;
		break;
	case kSaveFlow_SignIn:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_SignIn \n");
		AllocateSaveBuffer(manager->m_fileSystem.m_pSaveBuffer);
		step = kSaveFlow_DeviceRemovedCheck;
		break;
	case kSaveFlow_DeviceRemovedCheck:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DeviceRemovedCheck \n");
		if (manager->m_fileSystem.m_profileOk)
		{
			manager->m_fileSystem.m_profileOk = true;
			manager->IssueCommand(kCommand_ForceSelectMedia);
			step = kSaveFlow_DeviceRemovedCheckCallDialog;
		}
		else
		{
			step = kSaveFlow_DeviceSelect;
		}
		break;
	case kSaveFlow_DeviceRemovedCheckCallDialog:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DeviceRemovedCheckCallDialog \n");
		manager->ShowDialog(kDIALOG_WARN_DEVICE_REMOVED, 1);
		step = kSaveFlow_DeviceRemovedCheckResult;
		break;
	case kSaveFlow_DeviceRemovedCheckResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DeviceRemovedCheckResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kSaveFlow_DeviceSelect;
		}
		else if (result == 1)
		{
			step = kSaveFlow_ContinueWithOutSavingCallDialog;
		}
		break;
	case kSaveFlow_ContinueWithOutSavingCallDialog:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_ContinueWithOutSavingCallDialog \n");
		manager->ShowDialog(kDIALOG_CONFIRM_CONTINUE_WITHOUT_SAVING, 1);
		step = kSaveFlow_ContinueWithOutSavingResult;
		break;
	case kSaveFlow_ContinueWithOutSavingResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_ContinueWithOutSavingResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			manager->m_fileSystem.m_haveSave = false;
			manager->m_fileSystem.SetCmd(kCommand_ContinueWithoutSaving);
			manager->ShowDialog(kDIALOG_LOAD_ERROR, 1);
			step = kSaveFlow_Failed_ContinueWithoutSaving;
		}
		else if (result == 1)
		{
			step = kSaveFlow_DeviceSelect;
		}
		break;
	case kSaveFlow_Failed_ContinueWithoutSaving:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_Failed_ContinueWithoutSaving \n");
		step = kSaveFlow_Complete;
		break;
	case kSaveFlow_DeviceSelect:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DeviceSelect \n");
		manager->IssueCommand(kCommand_SelectMediaSave);
		step = kSaveFlow_DeviceSelectResult;
		break;
	case kSaveFlow_DeviceSelectResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DeviceSelectResult \n");
		if (manager->m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done)
		{
			step = kSaveFlow_DataValidityCheck;
		}
		else
		{
			manager->m_fileSystem.m_haveSave = false;
			manager->IssueCommand(kCommand_ForceSelectMedia);
			step = kSaveFlow_DataDeviceError;
		}
		break;
	case kSaveFlow_DataDeviceError:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataDeviceError \n");
		if (const int dialog = manager->GetErrorDialog())
		{
			manager->ShowDialog(dialog, 1);
			step = kSaveFlow_DataDeviceResult;
		}
		else
		{
			step = kSaveFlow_Failed_DeviceError;
		}
		break;
	case kSaveFlow_DataDeviceResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataDeviceResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kSaveFlow_DeviceRemovedCheck;
		}
		else if (result == 1)
		{
			step = kSaveFlow_ContinueWithOutSavingCallDialog;
		}
		break;
	case kSaveFlow_Failed_DeviceError:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_Failed_DeviceError \n");
		step = kSaveFlow_Complete;
		break;
	case kSaveFlow_DataValidityCheck:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataValidityCheck \n");
		manager->IssueCommand(kCommand_CheckSaveFileExists);
		step = kSaveFlow_DataValidityCheckResult;
		break;
	case kSaveFlow_DataValidityCheckResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataValidityCheckResult \n");
		step = manager->m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done ? kSaveFlow_DataTimeCheck : kSaveFlow_DataValidityError;
		break;
	case kSaveFlow_DataValidityError:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataValidityError \n");
		manager->ShowDialog(kDIALOG_LOAD_CREATE_SAVE, 1);
		step = kSaveFlow_DataValidityErrorResult;
		break;
	case kSaveFlow_DataValidityErrorResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataValidityErrorResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kSaveFlow_SaveData;
		}
		else if (result == 1)
		{
			manager->IssueCommand(kCommand_ForceSelectMedia);
			step = kSaveFlow_DeviceRemovedCheck;
		}
		else if (result == 2)
		{
			manager->IssueCommand(kCommand_ForceSelectMedia);
			step = kSaveFlow_ContinueWithOutSavingCallDialog;
		}
		break;
	case kSaveFlow_DataTimeCheck:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataTimeCheck \n");
		manager->IssueCommand(kCommand_VerifyProfileTime);
		step = kSaveFlow_DataTimeCheckResult;
		break;
	case kSaveFlow_DataTimeCheckResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataTimeCheckResult \n");
		step = manager->m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done ? kSaveFlow_SaveData : kSaveFlow_DataFileTimeError;
		break;
	case kSaveFlow_DataFileTimeError:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataFileTimeError \n");
		manager->ShowDialog(kDIALOG_SAVE_NOT_CURRENT, 1);
		step = kSaveFlow_DataFileTimeErrorResult;
		break;
	case kSaveFlow_DataFileTimeErrorResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataFileTimeErrorResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			manager->ShowDialog(kDIALOG_CONFIRM_OVERWRITE, 1);
			step = kSaveFlow_DataConfirmOverwrite;
		}
		else if (result == 1)
		{
			manager->IssueCommand(kCommand_ForceSelectMedia);
			step = kSaveFlow_DeviceRemovedCheck;
		}
		else if (result == 2)
		{
			manager->IssueCommand(kCommand_ForceSelectMedia);
			step = kSaveFlow_ContinueWithOutSavingCallDialog;
		}
		break;
	case kSaveFlow_DataConfirmOverwrite:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataConfirmOverwrite \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kSaveFlow_SaveData;
		}
		else if (result == 1)
		{
			step = kSaveFlow_ContinueWithOutSavingCallDialog;
		}
		break;
	case kSaveFlow_SaveData:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_SaveData \n");
		if (manager->m_fileSystem.m_enabled && manager->m_fileSystem.m_haveSave)
		{
			PrepareSaveBuffer(manager->m_fileSystem.m_pSaveBuffer);
			if (const SeMemoryCardShowMessageFn show = manager->m_pShowMessage)
			{
				show(uLoadSaveEnumToErrorHash[kDIALOG_NOW_SAVING], manager->m_pMessageUser, 0);
			}
			manager->IssueCommand(kCommand_SaveProfile);
			manager->m_busyTime = 1.0f;
			step = kSaveFlow_SaveDataResult;
		}
		break;
	case kSaveFlow_SaveDataResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_SaveDataResult \n");
		manager->HideDialog(kDIALOG_NOW_SAVING);
		if (manager->m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done)
		{
			step = kSaveFlow_SaveDataSuccess;
		}
		else
		{
			manager->m_fileSystem.m_haveSave = false;
			if (const int dialog = manager->GetErrorDialog())
			{
				manager->ShowDialog(dialog, 1);
				step = kSaveFlow_SaveDataError;
			}
			else
			{
				step = kSaveFlow_Failed_ContinueWithoutSaving;
			}
		}
		break;
	case kSaveFlow_SaveDataError:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_SaveDataError \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kSaveFlow_DeviceRemovedCheck;
		}
		else if (result == 1)
		{
			step = kSaveFlow_ContinueWithOutSavingCallDialog;
		}
		else if (result == 2)
		{
			step = kSaveFlow_DataDelete;
		}
		break;
	case kSaveFlow_DataDelete:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataDelete \n");
		manager->ShowDialog(kDIALOG_DELETE_SAVE, 1);
		step = kSaveFlow_DataDeleteResult;
		break;
	case kSaveFlow_DataDeleteResult:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_DataDeleteResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			manager->IssueCommand(kCommand_DeleteProfile);
			step = kSaveFlow_SaveDataError;
		}
		break;
	case kSaveFlow_SaveDataSuccess:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_SaveDataSuccess \n");
		if (!manager->m_fileSystem.m_haveSave)
		{
			manager->m_fileSystem.m_haveSave = true;
		}
		step = kSaveFlow_Complete;
		break;
	case kSaveFlow_Complete:
		SlDebugPrintfNoLevel("\n UpdateSaveFlow: kSaveFlow_Complete \n");
		step = kSaveFlow_None;
		manager->m_fileSystem.FreeSaveBuffer();
		break;
	}
}

void SeMemoryCardManager::UpdateLoadFlow()
{
	SeMemoryCardManager* const manager = ms_pSE_RTTI_SINGLETON;
	int& step = manager->m_loadStep;
	int result;
	switch (step)
	{
	case kLoadFlow_None:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_None \n");
		manager->m_state = kState_Idle;
		break;
	case kLoadFlow_SignIn:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_SignIn \n");
		AllocateSaveBuffer(manager->m_fileSystem.m_pSaveBuffer);
		step = kLoadFlow_DeviceRemovedCheck;
		break;
	case kLoadFlow_DeviceRemovedCheck:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DeviceRemovedCheck \n");
		if (manager->m_fileSystem.m_profileOk)
		{
			manager->m_fileSystem.m_profileOk = true;
			manager->IssueCommand(kCommand_ForceSelectMedia);
			manager->ShowDialog(kDIALOG_WARN_DEVICE_REMOVED, 1);
			step = kLoadFlow_DeviceRemovedCheckResult;
		}
		else
		{
			step = kLoadFlow_DeviceSelect;
		}
		break;
	case kLoadFlow_DeviceRemovedCheckResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DeviceRemovedCheckResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kLoadFlow_DeviceSelect;
		}
		else if (result == 1)
		{
			step = kLoadFlow_ContinueWithoutLoadingCallDialog;
		}
		break;
	case kLoadFlow_DeviceSelect:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DeviceSelect \n");
		manager->IssueCommand(kCommand_SelectMediaLoad);
		step = kLoadFlow_DeviceSelectResult;
		break;
	case kLoadFlow_DeviceSelectResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DeviceSelectResult \n");
		step = manager->m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done ? kLoadFlow_DataValidityCheck : kLoadFlow_DataDeviceError;
		break;
	case kLoadFlow_DataDeviceError:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DataDeviceError \n");
		manager->m_fileSystem.m_haveSave = false;
		manager->IssueCommand(kCommand_ForceSelectMedia);
		step = kLoadFlow_DataDeviceCallDialog;
		break;
	case kLoadFlow_DataDeviceCallDialog:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DataDeviceCallDialog \n");
		if (const int dialog = manager->GetErrorDialog())
		{
			manager->ShowDialog(dialog, 1);
			step = kLoadFlow_DataDeviceErrorResult;
		}
		else
		{
			step = kLoadFlow_Failed_DeviceError;
		}
		break;
	case kLoadFlow_DataDeviceErrorResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DataDeviceErrorResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kLoadFlow_DeviceRemovedCheck;
		}
		else if (result == 1)
		{
			step = kLoadFlow_ContinueWithoutLoadingCallDialog;
		}
		break;
	case kLoadFlow_DataValidityCheck:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DataValidityCheck \n");
		manager->IssueCommand(kCommand_CheckSaveFileExists);
		step = kLoadFlow_DataValidityCheckResult;
		break;
	case kLoadFlow_DataValidityCheckResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DataValidityCheckResult \n");
		step = manager->m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done ? kLoadFlow_LoadData : kLoadFlow_LoadDataCheckError;
		break;
	case kLoadFlow_LoadDataCheckError:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataCheckError \n");
		manager->ShowDialog(kDIALOG_LOAD_CREATE_SAVE, 1);
		step = kLoadFlow_LoadDataCheckErrorResult;
		break;
	case kLoadFlow_LoadDataCheckErrorResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataCheckErrorResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kLoadFlow_LoadDataCreate;
		}
		else if (result == 1 || result == 2)
		{
			manager->IssueCommand(kCommand_ForceSelectMedia);
			step = kLoadFlow_ContinueWithoutLoadingCallDialog;
		}
		break;
	case kLoadFlow_LoadDataCreate:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataCreate \n");
		manager->IssueCommand(kCommand_CreateProfile);
		step = kLoadFlow_LoadDataCreateResult;
		break;
	case kLoadFlow_LoadDataCreateResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataCreateResult \n");
		step = manager->m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done ? kLoadFlow_LoadDataSuccess : kLoadFlow_LoadDataCreateError;
		break;
	case kLoadFlow_LoadDataCreateError:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataCreateError \n");
		manager->m_fileSystem.m_haveSave = false;
		manager->IssueCommand(kCommand_ForceSelectMedia);
		step = kLoadFlow_LoadDataCreateErrorCallDialog;
		break;
	case kLoadFlow_LoadDataCreateErrorCallDialog:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataCreateErrorCallDialog \n");
		if (const int dialog = manager->GetErrorDialog())
		{
			manager->ShowDialog(dialog, 1);
			step = kLoadFlow_LoadDataCreateErrorResult;
		}
		else
		{
			step = kLoadFlow_Failed_DataError;
		}
		break;
	case kLoadFlow_LoadDataCreateErrorResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataCreateErrorResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kLoadFlow_DeviceRemovedCheck;
		}
		else if (result == 1)
		{
			step = kLoadFlow_ContinueWithoutLoadingCallDialog;
		}
		else if (result == 2)
		{
			step = kLoadFlow_DeviceRemovedCheck;
		}
		break;
	case kLoadFlow_LoadData:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadData \n");
		if (const SeMemoryCardShowMessageFn show = manager->m_pShowMessage)
		{
			show(uLoadSaveEnumToErrorHash[kDIALOG_NOW_LOADING], manager->m_pMessageUser, 0);
		}
		manager->IssueCommand(kCommand_LoadProfile);
		manager->m_busyTime = 1.0f;
		step = kLoadFlow_LoadDataResult;
		break;
	case kLoadFlow_LoadDataResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataResult \n");
		manager->HideDialog(kDIALOG_NOW_LOADING);
		step = manager->m_fileSystem.m_result == SaveGameFileSystemCommon::kResult_Done ? kLoadFlow_LoadDataSuccess : kLoadFlow_LoadDataError;
		break;
	case kLoadFlow_LoadDataSuccess:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataSuccess \n");
		{
			SeMemoryCardBuffer* const buffer = manager->m_fileSystem.m_pSaveBuffer;
			manager->m_fileSystem.m_haveSave = true;
			memcpy(buffer->gameData, buffer->fileData, buffer->dataSize);
		}
		step = kLoadFlow_Complete;
		break;
	case kLoadFlow_LoadDataError:
		// (an error dialog only decides between deleting the data and failing; none is shown)
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataError \n");
		manager->m_fileSystem.m_haveSave = false;
		step = manager->GetErrorDialog() != 0 ? kLoadFlow_DataDelete : kLoadFlow_Failed_DataError;
		break;
	case kLoadFlow_LoadDataErrorResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_LoadDataErrorResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			step = kLoadFlow_ContinueWithoutLoadingCallDialog;
		}
		else if (result == 1)
		{
			step = kLoadFlow_DataDelete;
		}
		break;
	case kLoadFlow_DataDelete:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DataDelete \n");
		manager->m_fileSystem.m_haveSave = false;
		step = kLoadFlow_DataDeleteResult;
		break;
	case kLoadFlow_DataDeleteResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_DataDeleteResult \n");
		manager->IssueCommand(kCommand_DeleteProfile);
		step = kLoadFlow_DeviceRemovedCheck;
		break;
	case kLoadFlow_ContinueWithoutLoadingCallDialog:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_ContinueWithoutLoadingCallDialog \n");
		manager->ShowDialog(kDIALOG_CONFIRM_CONTINUE_WITHOUT_LOADING, 1);
		step = kLoadFlow_ContinueWithoutLoadingResult;
		break;
	case kLoadFlow_ContinueWithoutLoadingResult:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_ContinueWithoutLoadingResult \n");
		result = manager->m_dialogResult;
		manager->SetDialogResult(kDialogResult_None);
		if (result == 0)
		{
			manager->m_fileSystem.m_haveSave = false;
			manager->m_fileSystem.SetCmd(kCommand_ContinueWithoutSaving);
			manager->ShowDialog(kDIALOG_LOAD_ERROR, 1);
			step = kLoadFlow_Failed_ContinueWithoutSaving;
		}
		else if (result == 1)
		{
			step = kLoadFlow_DeviceSelect;
		}
		break;
	case kLoadFlow_Failed_DataError:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_Failed_DataError \n");
		step = kLoadFlow_Complete;
		break;
	case kLoadFlow_Failed_DeviceError:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_Failed_DeviceError \n");
		step = kLoadFlow_Complete;
		break;
	case kLoadFlow_Failed_ContinueWithoutSaving:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_Failed_ContinueWithoutSaving \n");
		step = kLoadFlow_Complete;
		break;
	case kLoadFlow_Complete:
		SlDebugPrintfNoLevel("\n UpdateLoadFlow: kLoadFlow_Complete \n");
		step = kLoadFlow_None;
		manager->m_fileSystem.FreeSaveBuffer();
		break;
	}
}

SeMemoryCardManager* SeMemoryCardManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A404

// the save handed to the file system, which then starts, and kept.
void SeMemoryCardManager::Initialise(SeMemoryCardSave* save)
{
	m_fileSystem.SetSave(save);
	m_fileSystem.PlatformInitialise();
	m_pSave = save;
}

// the file image: the data behind a header, in whole 0x800 blocks; any earlier one is freed
void AllocateSaveBuffer(SeMemoryCardBuffer* buffer)
{
	if (buffer->memory != 0)
	{
		operator delete[](buffer->memory);
	}
	buffer->fileSize = buffer->dataSize + 0x10;
	buffer->allocSize = (buffer->fileSize + 0x7FF) & 0xFFFFF800;
	buffer->memory = new (0x40) char[buffer->allocSize];
	memset(buffer->memory, 0, buffer->allocSize);
	buffer->header = reinterpret_cast<unsigned int*>(buffer->memory);
	buffer->fileData = buffer->header + SeMemoryCardBuffer::kHeaderWords;
}

SeMemoryCardManager::SeMemoryCardManager()
	: m_pShowMessage(0), m_pHideMessage(0), m_pMessageUser(0), m_state(kState_Idle), m_saveStep(kSaveFlow_None), m_loadStep(kLoadFlow_None),
	m_busyTime(0.0f), m_dialog(kDIALOG_NONE), m_dialogResult(kDialogResult_None), m_pSave(0), m_terminating(0)
{
}

void SeMemoryCardManager::OnRender()
{
}
