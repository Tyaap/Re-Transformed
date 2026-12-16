#pragma once
// The save transfer buffer of the memory card code, which the save file system holds. A save copies the
// game's data (SeMemoryCardSave::GetSaveDataPtr) behind a 16-byte header in one allocation; a load copies it
// back. The type and member names are descriptive guesses.

class SeMemoryCardBuffer
{
public:
	enum { kHeaderWords = 4 };  // the header in front of the data (0x10 bytes)

	SeMemoryCardBuffer()
	{
		memory = 0;
		header = 0;
		fileData = 0;
		gameData = 0;
		dataSize = 0;
		fileSize = 0;
		allocSize = 0;
	}

	unsigned int dataSize; // +0x00 bytes of game data (SeMemoryCardSave::GetSaveDataSize)
	unsigned int fileSize; // +0x04 dataSize + the header
	unsigned int allocSize; // +0x08 fileSize rounded up to 0x800
	unsigned int* header; // +0x0C [0] checksum of the rest of the file, [1] version (2),
	//       [2] checksum of the data, [3] dataSize
	unsigned int* fileData; // +0x10 the data in the file image (header + 0x10)
	void* gameData; // +0x14 the game's own copy
	char* memory; // +0x18 the allocation (0x40-aligned; header points at it)
};

void AllocateSaveBuffer(SeMemoryCardBuffer* buffer);  // 0x0046F150

// the callbacks the game installs in SeMemoryCardManager: one shows a message, the other takes it down, each
// with its user data; the names are guesses
typedef void (*SeMemoryCardShowMessageFn)(unsigned int message, void* user, void* error);
typedef void (*SeMemoryCardHideMessageFn)(unsigned int message, void* user);
