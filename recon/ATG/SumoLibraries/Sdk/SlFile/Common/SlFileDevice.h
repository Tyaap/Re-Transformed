#pragma once
// Hand-written. The device bank a file system is registered under (SlFile::ms_aaFileSystems[5][25]). An
// enumeration in the original: SlFileSystemEntry::GetDevice returns it. Enumerator names guessed; 0 = the memory / pack file handles, 1 = the disk.
enum SlFileDevice
{
	SlFileDevice_Default = 0,
	SlFileDevice_Disk = 1,
	SlFileDevice_Count = 5
};
