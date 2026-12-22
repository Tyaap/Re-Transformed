#pragma once
// The game's data files hold the classes of the 32-bit game as they are: 32-bit pointers, and the offsets that go with them.
// This library turns a loaded block into the same data in this build's layouts, in the same file format, so the code that
// uses it stays the same. It knows the engine's classes from their headers only.
//
// Only a 64-bit build needs it: in 32-bit the files' layouts are this build's own, OpenResources and FindResources hand back the
// block they are given, and ConvertResources (the tests) makes an equal one.

namespace DataConvert
{
	const bool kNeeded = sizeof(void*) != 4;

	enum Error
	{
		kError_None = 0,
		kError_Damaged,          // sizes or offsets lead out of the block
		kError_UnknownType,      // no layout for the chunk's resource type (m_type)
		kError_UnknownPointer,   // a relocation where the layout has no pointer
		kError_NotRelocated,     // a pointer with a value and no relocation
		kError_Overlap,          // two objects share bytes
		kError_UnknownTarget     // an offset into a resource whose type has no layout, or to no member of it
	};

	// what stopped a conversion: where in the block, the chunk's resource type and the place in its data
	struct Failure
	{
		Error m_error;
		unsigned int m_chunk;
		unsigned int m_type;
		unsigned int m_offset;
	};
	const char* GetErrorText(Error error);

	// A resource file's first buffer (SlResourceDatabase_RegisterData) converted: a new block (FreeBlock) and its size, 0 when
	// the block itself is damaged. A chunk that cannot be converted is left out, with the type 0, and the first of them told in
	// failure (kError_None without one); a chunk of another version, which the game does not read, is left without its data.
	// The pointers are still offsets, for the caller to relocate.
	void* ConvertResources(const void* data, unsigned int size, unsigned int* newSize, Failure* failure);
	void FreeBlock(void* block);

	// The same for the resource database, which is told the file's own block when it registers and when it unregisters: the
	// converted block is kept with it until the owner frees the file's (ReleaseResources).
	void* OpenResources(void* data, unsigned int& size, Failure* failure);   // to register: 0 when it could not be converted
	void* FindResources(void* data, unsigned int& size);                     // to unregister: 0 when it is not open
	void ReleaseResources(void* data);

	// A SumoTool file (menus, HUD, texts, fonts) and its relocations, converted: both made with new[]. A chunk that cannot be
	// converted is left out and told in failure (kError_None without one); false when the file itself is damaged.
	struct SumoToolFile
	{
		char* m_pData;
		unsigned int m_size;
		char* m_pRelocs;
		unsigned int m_relocsSize;
	};
	bool ConvertSumoTool(const char* data, unsigned int size, const char* relocs, unsigned int relocsSize, SumoToolFile& converted,
		Failure* failure);

	// The navigation data converted: a new block (FreeBlock), 0 when it could not be (version 9 only). Its pointers are still
	// offsets from its chunk's data.
	void* ConvertNavigation(const void* data, unsigned int size, unsigned int* newSize, Failure* failure);

	// A data table (.dat, .zat; ExcelData) converted, its texts with it: a new block, which FreeTable frees. Its pointers are
	// still offsets from its start. stringType: the type of the cells that hold a text.
	void* ConvertTable(const void* data, unsigned int stringType);
	inline void* OpenTable(void* data, unsigned int stringType)
	{
		return kNeeded && data != 0 ? ConvertTable(data, stringType) : data;
	}
	inline void FreeTable(void* table)
	{
		if (kNeeded)
		{
			FreeBlock(table);
		}
	}
}
