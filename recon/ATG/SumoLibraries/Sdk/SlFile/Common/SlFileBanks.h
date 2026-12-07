#pragma once
// Hand-written. The SlFile file system banks (0..4, the SlFileDevice value): defined in
// SlFile.cpp.
class SlFileSystem;

void SlFile_SetFileSystemEnabledByName(int bank, const char* name, bool enabled); // 0x00606230
void SlFile_AddFileSystem(int bank, SlFileSystem* fileSystem);                   // 0x00606450
SlFileSystem* SlFile_RemoveOneFileSystem(int bank, const char* name);           // 0x00607730
