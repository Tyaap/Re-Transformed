#pragma once
// Hand-written. The save transfer buffer of the memory card code: SaveGameFileSystemCommon +0x40
// points at it (SeMemoryCardManager +0x144, as the manager holds the file system at +0x104). A
// save copies the game's data (SeMemoryCardSave::GetSaveDataPtr) behind a 0x10-byte header in one
// allocation; a load copies it back. The type and member names are descriptive guesses.

class SeMemoryCardBuffer
{
public:
	enum { kHeaderWords = 4 };  // the header in front of the data (0x10 bytes)

	unsigned int dataSize;      // +0x00 bytes of game data (SeMemoryCardSave::GetSaveDataSize)
	unsigned int fileSize;      // +0x04 dataSize + the header
	unsigned int allocSize;     // +0x08 fileSize rounded up to 0x800
	unsigned int* header;       // +0x0C [0] checksum of the rest of the file, [1] version (2),
	//       [2] checksum of the data, [3] dataSize
	unsigned int* fileData;     // +0x10 the data in the file image (header + 0x10)
	void* gameData;             // +0x14 the game's own copy
	char* memory;               // +0x18 the allocation (0x40-aligned; header points at it)
};

void AllocateSaveBuffer(SeMemoryCardBuffer* buffer);                  // 0x0046F150

// the callbacks the game installs in SeMemoryCardManager (+0xD4 shows a message, +0xD8 takes it
// down; +0xDC is their user data); the names are guesses
typedef void (*SeMemoryCardShowMessageFn)(unsigned int message, void* user, void* error);
typedef void (*SeMemoryCardHideMessageFn)(unsigned int message, void* user);
