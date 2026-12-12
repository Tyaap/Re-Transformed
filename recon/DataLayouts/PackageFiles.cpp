// PackageFiles.cpp: the tables of contents of the data packs (SlFileSystemPackFile) and of the sound packages (.pck,
// CAkFilePackageLUT), read as they are.
// Changing one of these sizes or member offsets breaks reading that data.

#include <stddef.h>

#include "SlAudio_Wwise/Common/FilePackage/SlAudio_Wwise_FilePackage.h"
#include "SlFile/Common/SlPackFileTOCEntry.h"

// SlAudio_Wwise/Common/FilePackage/SlAudio_Wwise_FilePackage.h
static_assert(sizeof(CAkFilePackageLUT::FileEntry32) == 0x14, "layout of CAkFilePackageLUT::FileEntry32");
static_assert(offsetof(CAkFilePackageLUT::FileEntry32, fileID) == 0x0, "layout of CAkFilePackageLUT::FileEntry32");
static_assert(offsetof(CAkFilePackageLUT::FileEntry32, blockSize) == 0x4, "layout of CAkFilePackageLUT::FileEntry32");
static_assert(offsetof(CAkFilePackageLUT::FileEntry32, fileSize) == 0x8, "layout of CAkFilePackageLUT::FileEntry32");
static_assert(offsetof(CAkFilePackageLUT::FileEntry32, startBlock) == 0xC, "layout of CAkFilePackageLUT::FileEntry32");
static_assert(offsetof(CAkFilePackageLUT::FileEntry32, languageID) == 0x10, "layout of CAkFilePackageLUT::FileEntry32");
static_assert(sizeof(CAkFilePackageLUT::FileEntry64) == 0x18, "layout of CAkFilePackageLUT::FileEntry64");
static_assert(offsetof(CAkFilePackageLUT::FileEntry64, fileID) == 0x0, "layout of CAkFilePackageLUT::FileEntry64");
static_assert(offsetof(CAkFilePackageLUT::FileEntry64, blockSize) == 0x8, "layout of CAkFilePackageLUT::FileEntry64");
static_assert(offsetof(CAkFilePackageLUT::FileEntry64, fileSize) == 0xC, "layout of CAkFilePackageLUT::FileEntry64");
static_assert(offsetof(CAkFilePackageLUT::FileEntry64, startBlock) == 0x10, "layout of CAkFilePackageLUT::FileEntry64");
static_assert(offsetof(CAkFilePackageLUT::FileEntry64, languageID) == 0x14, "layout of CAkFilePackageLUT::FileEntry64");
static_assert(sizeof(CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry32>) == 0x18, "layout of CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry32>");
static_assert(offsetof(CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry32>, numFiles) == 0x0, "layout of CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry32>");
static_assert(offsetof(CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry32>, entries) == 0x4, "layout of CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry32>");
static_assert(sizeof(CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry64>) == 0x1C, "layout of CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry64>");
static_assert(offsetof(CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry64>, numFiles) == 0x0, "layout of CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry64>");
static_assert(offsetof(CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry64>, entries) == 0x4, "layout of CAkFilePackageLUT::FileTable<CAkFilePackageLUT::FileEntry64>");
static_assert(sizeof(CAkFilePackageLUT::StringMap) == 0xC, "layout of CAkFilePackageLUT::StringMap");
static_assert(offsetof(CAkFilePackageLUT::StringMap, uNumStrings) == 0x0, "layout of CAkFilePackageLUT::StringMap");
static_assert(offsetof(CAkFilePackageLUT::StringMap, strings) == 0x4, "layout of CAkFilePackageLUT::StringMap");
static_assert(sizeof(CAkFilePackageLUT::StringMap::StringEntry) == 0x8, "layout of CAkFilePackageLUT::StringMap::StringEntry");
static_assert(offsetof(CAkFilePackageLUT::StringMap::StringEntry, uOffset) == 0x0, "layout of CAkFilePackageLUT::StringMap::StringEntry");
static_assert(offsetof(CAkFilePackageLUT::StringMap::StringEntry, uID) == 0x4, "layout of CAkFilePackageLUT::StringMap::StringEntry");

// SlFile/Common/SlPackFileTOCEntry.h
static_assert(sizeof(SlPackFileHeader) == 0x1C, "layout of SlPackFileHeader");
static_assert(offsetof(SlPackFileHeader, m_signature) == 0x0, "layout of SlPackFileHeader");
static_assert(offsetof(SlPackFileHeader, m_numPackFiles) == 0x10, "layout of SlPackFileHeader");
static_assert(offsetof(SlPackFileHeader, m_entriesOffset) == 0x14, "layout of SlPackFileHeader");
static_assert(offsetof(SlPackFileHeader, m_namesOffset) == 0x18, "layout of SlPackFileHeader");
static_assert(sizeof(SlPackFileTOCEntry) == 0x18, "layout of SlPackFileTOCEntry");
static_assert(offsetof(SlPackFileTOCEntry, m_hash) == 0x0, "layout of SlPackFileTOCEntry");
static_assert(offsetof(SlPackFileTOCEntry, m_flags) == 0x4, "layout of SlPackFileTOCEntry");
static_assert(offsetof(SlPackFileTOCEntry, m_packIndex) == 0x8, "layout of SlPackFileTOCEntry");
static_assert(offsetof(SlPackFileTOCEntry, m_offset) == 0xC, "layout of SlPackFileTOCEntry");
static_assert(offsetof(SlPackFileTOCEntry, m_firstChild) == 0xC, "layout of SlPackFileTOCEntry");
static_assert(offsetof(SlPackFileTOCEntry, m_size) == 0x10, "layout of SlPackFileTOCEntry");
static_assert(offsetof(SlPackFileTOCEntry, m_childCount) == 0x10, "layout of SlPackFileTOCEntry");
static_assert(offsetof(SlPackFileTOCEntry, m_nameOffset) == 0x14, "layout of SlPackFileTOCEntry");
