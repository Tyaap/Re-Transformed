#pragma once
// A pack file's table of contents (SlFileSystemPackFile, loaded from <name>.toc):
// a header, then the entries (0x18 bytes each) at m_entriesOffset and, when m_namesOffset is not
// 0, the entries' names (text at m_namesOffset + an entry's m_nameOffset). Entry 0 is the root
// directory; a directory's children are m_childCount entries from index m_firstChild, searched
// by an FNV-1 hash of the normalised name (SlFileSystemPackFile::FindTOCEntryByName).
// A file's data is m_size bytes at m_offset in the pack file m_packIndex (<name>.M<index>).
// A table that starts with the munged signature is unmunged after loading.
// Guessed: the names; m_hash being the FNV-1 hash of the name (as the search computes it).

enum
{
	kTOCEntry_Directory = 1  // SlPackFileTOCEntry::m_flags (guessed)
};

struct SlPackFileTOCEntry
{
	unsigned int m_hash; // +0x00 FNV-1 hash of the normalised name
	unsigned char m_flags; // +0x04 bit 0: a directory (read as a byte)
	unsigned int m_packIndex; // +0x08 index into the pack file system's pack handles
	union
	{
		unsigned int m_offset; // +0x0C a file's offset in its pack
		unsigned int m_firstChild; // +0x0C a directory's first child entry
	};
	union
	{
		unsigned int m_size; // +0x10 a file's size
		unsigned int m_childCount; // +0x10 a directory's number of children
	};
	unsigned int m_nameOffset; // +0x14 the name's offset in the names (when there are names)
};

struct SlPackFileHeader
{
	static const unsigned char MUNGED_IDENT[16];  // 0x00A5AE40 (SlFileSystemPackFile.cpp)

	unsigned int m_signature[4]; // +0x00 the munged signature until the table is unmunged
	unsigned int m_numPackFiles; // +0x10
	unsigned int m_entriesOffset; // +0x14 from the start of the table
	unsigned int m_namesOffset; // +0x18 from the start of the table; 0: no names

	// the table's entries and names follow the header in the same block (self-relative offsets)
	const SlPackFileTOCEntry* GetTOCEntryByIndex(unsigned int index) const
	{
		return reinterpret_cast<const SlPackFileTOCEntry*>(reinterpret_cast<const char*>(this) + m_entriesOffset) + index;
	}
	const char* GetName(const SlPackFileTOCEntry& entry) const
	{
		return reinterpret_cast<const char*>(this) + m_namesOffset + entry.m_nameOffset;
	}
};
