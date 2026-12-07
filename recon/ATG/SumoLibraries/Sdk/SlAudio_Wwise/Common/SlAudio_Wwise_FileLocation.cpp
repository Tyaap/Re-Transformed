// The sound bank location (SlAudio_Wwise/Common/SlAudio_Wwise_LowLevelIO.h) keeps the base path and the
// language directory; both are set with Sprintf("%s").
#include "SlMemory/Common/SlMemory.h"
#include "SlAudio_Wwise_LowLevelIO.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SlDebug.h"

void SlAudio_Wwise_FileLocation::SetBasePath(const char* path)
{
	m_basePath.Sprintf("%s", path);
}

void SlAudio_Wwise_FileLocation::SetLanguageDir(const char* directory)
{
	m_languageDir.Sprintf("%s", directory);
}

// a file id becomes "<dir><id>.bnk" for a bank or "<dir><id>.wem" for a streamed file, the
// directory being the language one for language-specific files and the base path otherwise
void SlAudio_Wwise_FileLocation::GetFullFilePath(AkFileID fileID, SlStringT<char>& path, AkFileSystemFlags* flags, AkOpenMode)
{
	// a switch on the codec in each directory: the bank, XMA and Vorbis (the same path as the
	// others), the rest
	if (flags->bIsLanguageSpecific)
	{
		switch (flags->uCodecID)
		{
		case AKCODECID_BANK:
			path.Sprintf("%s%u.bnk", m_languageDir.AsChar(), fileID);
			break;
		case AKCODECID_XMA:
		case AKCODECID_VORBIS:
			path.Sprintf("%s%u.wem", m_languageDir.AsChar(), fileID);
			break;
		default:
			path.Sprintf("%s%u.wem", m_languageDir.AsChar(), fileID);
			break;
		}
	}
	else
	{
		switch (flags->uCodecID)
		{
		case AKCODECID_BANK:
			path.Sprintf("%s%u.bnk", m_basePath.AsChar(), fileID);
			break;
		case AKCODECID_XMA:
		case AKCODECID_VORBIS:
			path.Sprintf("%s%u.wem", m_basePath.AsChar(), fileID);
			break;
		default:
			path.Sprintf("%s%u.wem", m_basePath.AsChar(), fileID);
			break;
		}
	}
}

// by name: "<dir><name>", the directory being the language one for language-specific files and
// the base path otherwise; an empty name is reported and gives no path
void SlAudio_Wwise_FileLocation::GetFullFilePath(SlStringT<char> fileName, SlStringT<char>& path, AkFileSystemFlags* flags, AkOpenMode)
{
	if (fileName.m_pData == 0 || fileName.m_pData[0] == 0)
	{
		SlDebugPrintfNoLevel("\n SlAudio_Wwise_AkIOHookAysnc::GetFullFilePath Invalid file name ");
		return;
	}
	const char* const directory = !flags->bIsLanguageSpecific ? m_basePath.AsChar() : m_languageDir.AsChar();
	path.Sprintf("%s%s", directory, fileName.AsChar());
}
