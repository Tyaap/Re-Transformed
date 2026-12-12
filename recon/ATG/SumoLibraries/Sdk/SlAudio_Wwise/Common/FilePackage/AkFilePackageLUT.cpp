// The tables of a package header (SlAudio_Wwise/Common/FilePackage/SlAudio_Wwise_FilePackage.h). An external
// source's file name maps to its 64-bit id: the name in narrow characters, lower-cased (A..Z
// only), hashed with 64-bit FNV-1 (multiply by the prime, then xor each byte).
#include "SlAudio_Wwise_FilePackage.h"

namespace
{
	const AkUInt64 kFnvOffsetBasis = 0xCBF29CE484222325ULL;
	const AkUInt64 kFnvPrime = 0x100000001B3ULL;

#define AKPK_CURRENT_VERSION (1)  // the package format this reader takes

	// the package header: "AKPK", the header size, the version, the sizes of the language map and
	// the bank, streamed file and external tables; the tables follow
	struct Header
	{
		AkUInt32 tag;
		AkUInt32 headerSize;
		AkUInt32 version;
		AkUInt32 languageMapSize;
		AkUInt32 soundBanksSize;
		AkUInt32 stmFilesSize;
		AkUInt32 externalsSize;
	};
	static_assert(sizeof(Header) == 0x1C, "package header");
}

CAkFilePackageLUT::CAkFilePackageLUT() : m_curLangID(0), m_pLangMap(0), m_pSoundBanks(0), m_pStmFiles(0), m_pExternals(0)
{
}

CAkFilePackageLUT::~CAkFilePackageLUT()
{
}

AKRESULT CAkFilePackageLUT::Setup(AkUInt8* header, AkUInt32 headerSize)
{
	const Header* const fields = reinterpret_cast<const Header*>(header);
	// the header size, then the version
	if (headerSize < sizeof(Header) + fields->languageMapSize + fields->soundBanksSize + fields->stmFilesSize + fields->externalsSize)
	{
		return AK_Fail;
	}
	// an older package format is refused (version below 1)
	if (fields->version < AKPK_CURRENT_VERSION)
	{
		return AK_Fail;
	}
	AkUInt8* table = header + sizeof(Header);
	m_pLangMap = reinterpret_cast<StringMap*>(table);
	table += fields->languageMapSize;
	m_pSoundBanks = reinterpret_cast<const FileTable32*>(table);
	table += fields->soundBanksSize;
	m_pStmFiles = reinterpret_cast<const FileTable32*>(table);
	m_pExternals = reinterpret_cast<const FileTable64*>(table + fields->stmFilesSize);
	return AK_Success;
}

// a bank's id: its name without the extension, hashed as the sound engine does
AkFileID CAkFilePackageLUT::GetSoundBankID(const AkOSChar* bankName)
{
	const size_t count = wcslen(bankName) + 1;
	AkOSChar* const name = static_cast<AkOSChar*>(AkAlloca(count * sizeof(AkOSChar)));
	AKPLATFORM::SafeStrCpy(name, bankName, count);
	for (AkOSChar* at = name; *at != 0; ++at)
	{
		if (*at == L'.')
		{
			*at = 0;
			break;
		}
	}
	return AK::SoundEngine::GetIDFromString(name);
}

// A..Z to lower case
void CAkFilePackageLUT::_MakeLower(AkOSChar* text)
{
	const size_t length = wcslen(text);
	for (size_t i = 0; i < length; ++i)
	{
		if (text[i] >= L'A' && text[i] <= L'Z')
		{
			text[i] = static_cast<AkOSChar>(text[i] + (L'a' - L'A'));
		}
	}
}

// the id of a name in a string map (sorted, compared in lower case), 0 when it is not there
AkUInt32 CAkFilePackageLUT::StringMap::GetID(const AkOSChar* text)
{
	const size_t count = wcslen(text) + 1;
	AkOSChar* const name = static_cast<AkOSChar*>(AkAlloca(count * sizeof(AkOSChar)));
	AKPLATFORM::SafeStrCpy(name, text, count);
	_MakeLower(name);
	AkInt32 low = 0;
	AkInt32 high = static_cast<AkInt32>(uNumStrings) - 1;
	do
	{
		const AkInt32 middle = low + (high - low) / 2;
		const AkOSChar* const entry = reinterpret_cast<const AkOSChar*>(reinterpret_cast<const AkUInt8*>(this) + strings[middle].uOffset);
		const int order = wcscmp(entry, name);
		if (order == 0)
		{
			return strings[middle].uID;
		}
		if (order < 0)
		{
			low = middle + 1;
		}
		else
		{
			high = middle - 1;
		}
	} while (low <= high);
	return 0;
}

// the current language by name (AK_InvalidLanguage when the package has several but not this one)
AKRESULT CAkFilePackageLUT::SetCurLanguage(const AkOSChar* language)
{
	m_curLangID = 0;
	if (m_pLangMap != 0 && language != 0)
	{
		const AkUInt16 id = static_cast<AkUInt16>(m_pLangMap->GetID(language));
		if (id == 0 && m_pLangMap->uNumStrings > 1)
		{
			return AK_InvalidLanguage;
		}
		m_curLangID = id;
	}
	return AK_Success;
}

AkUInt64 CAkFilePackageLUT::GetExternalID(const AkOSChar* name)
{
	const AkUInt32 count = static_cast<AkUInt32>(wcslen(name)) + 1;
	char* const text = static_cast<char*>(_alloca(count));
	AKPLATFORM::AkWideCharToChar(name, count, text);
	const size_t length = strlen(text);
	for (size_t i = 0; i < length; ++i)
	{
		if (text[i] >= 'A' && text[i] <= 'Z')
		{
			text[i] += 'a' - 'A';
		}
	}
	AkUInt64 hash = kFnvOffsetBasis;
	for (const unsigned char* at = reinterpret_cast<const unsigned char*>(text); at < reinterpret_cast<const unsigned char*>(text) + length; ++at)
	{
		hash *= kFnvPrime;
		hash ^= *at;
	}
	return hash;
}

// a binary search on the id, then the language
const CAkFilePackageLUT::FileEntry32* CAkFilePackageLUT::LookupFile32(AkFileID fileID, const FileTable32* table, bool languageSpecific)
{
	const FileEntry32* const entries = table->entries;
	const AkUInt16 language = languageSpecific ? m_curLangID : 0;
	AkInt32 low = 0;
	AkInt32 high = static_cast<AkInt32>(table->numFiles) - 1;
	do
	{
		const AkInt32 middle = (high - low) / 2 + low;
		if (entries[middle].fileID > fileID)
		{
			high = middle - 1;
		}
		else if (entries[middle].fileID < fileID)
		{
			low = middle + 1;
		}
		else
		{
			// the right ID: check the language
			if (entries[middle].languageID > language)
			{
				high = middle - 1;
			}
			else if (entries[middle].languageID < language)
			{
				low = middle + 1;
			}
			else
			{
				return entries + middle;
			}
		}
	} while (low <= high);
	return 0;
}

const CAkFilePackageLUT::FileEntry64* CAkFilePackageLUT::LookupFile64(AkUInt64 fileID, const FileTable64* table, bool languageSpecific)
{
	const FileEntry64* const entries = table->entries;
	const AkUInt16 language = languageSpecific ? m_curLangID : 0;
	AkInt32 low = 0;
	AkInt32 high = static_cast<AkInt32>(table->numFiles) - 1;
	do
	{
		const AkInt32 middle = (high - low) / 2 + low;
		if (entries[middle].fileID > fileID)
		{
			high = middle - 1;
		}
		else if (entries[middle].fileID < fileID)
		{
			low = middle + 1;
		}
		else
		{
			// the right ID: check the language
			if (entries[middle].languageID > language)
			{
				high = middle - 1;
			}
			else if (entries[middle].languageID < language)
			{
				low = middle + 1;
			}
			else
			{
				return entries + middle;
			}
		}
	} while (low <= high);
	return 0;
}

// a bank (from the bank table) or a streamed file
const CAkFilePackageLUT::FileEntry32* CAkFilePackageLUT::LookupFile(AkFileID fileID, AkFileSystemFlags* flags)
{
	const FileTable32* table = m_pSoundBanks;
	if (flags->uCodecID != AKCODECID_BANK || table == 0 || table->numFiles == 0)
	{
		table = m_pStmFiles;
		if (table == 0 || table->numFiles == 0)
		{
			return 0;
		}
	}
	return LookupFile32(fileID, table, flags->bIsLanguageSpecific);
}

// an external source
const CAkFilePackageLUT::FileEntry64* CAkFilePackageLUT::LookupFile(AkUInt64 fileID, AkFileSystemFlags* flags)
{
	if (flags->uCompanyID != AKCOMPANYID_AUDIOKINETIC_EXTERNAL || m_pExternals == 0 || m_pExternals->numFiles == 0)
	{
		return 0;
	}
	return LookupFile64(fileID, m_pExternals, flags->bIsLanguageSpecific);
}
