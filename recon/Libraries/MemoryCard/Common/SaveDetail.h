#pragma once
// Types.h: include (SaveGameFileSystemCommon::GetSaveDetail takes it by value)
// Hand-written. Which detail of the save SaveGameFileSystem::GetSaveDetail returns. Known: 0, the save file name
// (SeMemoryCardManager::GetSaveDetail: the fileName of the current language's g_SeMemoryCardManager_saveDetails row);
// the PC has no other detail. Guessed: the name.
enum SaveDetail
{
	SaveDetail_FileName = 0
};
