#pragma once
// The save-game commands (SaveGameFileSystemCommon::SetCmd, SeMemoryCardManager::SetWaitingForCommand): hashes whose
// names are not found, given descriptive names from the Command_ function each one runs (two run
// Command_AsyncCheckFreeSpace; ContinueWithoutSaving turns autosave off). These names do NOT hash to the
// values: replace an entry with a HASH_ name when its real name is found.
//
// Guessed: enumerators, the enum unnamed.
enum : unsigned int
{
	DESC_Command_CheckSaveFileExists = 0x5E216227,
	DESC_Command_LoadProfile = 0x2D3C67E9,
	DESC_Command_SelectMediaLoad = 0x27471F0C,
	DESC_Command_SaveProfile = 0x0B6D395D,
	DESC_Command_AsyncCheckFreeSpaceA = 0x26061394,
	DESC_Command_AsyncCheckFreeSpaceB = 0x8CC055F1,
	DESC_Command_CreateProfile = 0x2835F172,
	DESC_Command_RecheckUserSignIn = 0x56A37D1E,
	DESC_Command_Format = 0x32603D69,
	DESC_Command_SelectMediaSave = 0x4DCF8C97,
	DESC_Command_ContinueWithoutSaving = 0x57A36CB2,
	DESC_Command_DeleteFreeUpSpace = 0x975B6370,
	DESC_Command_ForceSelectMedia = 0x718D764E,
	DESC_Command_CheckUserSignIn = 0x8BE46CC2,
	DESC_Command_VerifyProfileTime = 0x940A8FDF,
	DESC_Command_Repair = 0xC9FE1F8D,
	DESC_Command_DeleteProfile = 0xD803FEB3,
	DESC_Command_CheckFreeSpace = 0xED71BD66
};
