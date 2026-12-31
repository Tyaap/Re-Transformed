#include "ResourceHandlerSumoTool.h"
#include "ResourceDataBaseEntry.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/DataConvert/Common/DataConvert.h"
#include "zlib.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "SlFile/Common/SlFile.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "SiffLoaderClass.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "Libraries/SumoPlatform/Common/SumoPlatformLanguage.h"
#include <stdio.h>

// The loader of a SumoTool package resource (type 4): it keeps the entry it loads. When
// the last file of the package arrives, OnEvent links the package and queues MarkFileAsLoaded on
// the renderer, which marks the entry ready.
// The package goes: each of its two files is unlinked (when it was linked) and freed, the textures of its
// ".gpu" data unregistered under the entry's name (for the second file, with the suffix of the language),
// then the load set itself and every file handle but the last.

namespace
{
	// one file of a compressed bundle: its six entries lead the bundle
	struct SumoToolPackedFile
	{
		unsigned int m_offset;      // from the start of the bundle
		unsigned int m_size;        // inflated
		unsigned int m_packedSize;
	};
	static_assert(sizeof(SumoToolPackedFile) == 0xC, "bundle entry");

	// where an entry of the bundle is inflated to
	struct SumoToolUnpackTarget
	{
		char** m_pData;
		unsigned int* m_pSize;
		int m_plain;                // allocated without the asynchronous flag
	};

	// Guessed: the names (the file each stage opens). The file LoadNextFile opens next, in m_stage: the
	// compressed bundle (".stz", which holds them all, so the rest are skipped), else the data, GPU data and
	// relocations, each plain and with the language suffix.
	enum
	{
		kStage_Bundle = 0,
		kStage_Data = 1,
		kStage_LanguageData = 2,
		kStage_Gpu = 3,
		kStage_LanguageGpu = 4,
		kStage_Relocations = 5,
		kStage_LanguageRelocations = 6,
		kStage_Done = 7
	};

	// A 64-bit build: a file and its relocations replaced by their converted ones; what cannot be converted is left out.
	void ConvertFile(SiffLoadSetFile& file, const char* name)
	{
		if (!DataConvert::kNeeded || file.m_pData == 0 || file.m_pRelocations == 0)
		{
			return;
		}
		DataConvert::SumoToolFile converted = {};
		DataConvert::Failure failure;
		DataConvert::ConvertSumoTool(file.m_pData, file.m_size, file.m_pRelocations, file.m_relocationSize, converted, &failure);
		if (failure.m_error != DataConvert::kError_None)
		{
			SlDebugPrintf(SlDebugLevel_Error, "SumoTool data not converted: %s, %s, chunk %x, type %x, offset %x\n", name,
				DataConvert::GetErrorText(failure.m_error), failure.m_chunk, failure.m_type, failure.m_offset);
		}
		delete[] file.m_pData;
		delete[] file.m_pRelocations;
		file.m_pData = converted.m_pData;
		file.m_size = converted.m_size;
		file.m_pRelocations = converted.m_pRelocs;
		file.m_relocationSize = converted.m_relocsSize;
	}
}

// a renderer task (OnEvent queues it once the package is linked)
void SumoToolResourceLoadEvent::MarkFileAsLoaded(SlRenderContext& context, void* data)
{
	m_pEntry->m_ready = 1;
}

// zlib's allocation hooks for inflating a packed SumoTool file (LinkSumoToolFile): plain arrays
// from the global allocator.
voidpf SumoToolResourceLoadEvent_zlAlloc(voidpf, uInt items, uInt size)
{
	return new unsigned char[items * size];
}

void SumoToolResourceLoadEvent_zlFree(voidpf, voidpf address)
{
	delete[] static_cast<unsigned char*>(address);
}

// The event's entry and a copy of the entry's path (empty for no entry).
void SumoToolResourceLoadEvent::Reset(ResourceDataBaseEntry* entry)
{
	m_pEntry = entry;
	m_stage = kStage_Bundle;
	if (entry == 0)
	{
		m_path = "";
	}
	else
	{
		m_path = entry->m_path;
	}
}

// a renderer task: the data is the address of the pointer to a buffer to free
void SumoToolResourceLoadEvent::UnlinkSumoToolFileGPUData(SlRenderContext& context, void* data)
{
	m_lock.Lock();
	if (data != 0)
	{
		char** const buffer = *static_cast<char***>(data);
		if (buffer != 0 && *buffer != 0)
		{
			delete[] * buffer;
			*buffer = 0;
		}
	}
	m_lock.Unlock();
}

void SumoToolResourceLoadEvent::LinkSumoToolFile()
{
	SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\ResourceHandlerSumoTool.cpp", 268);
	SlDebugPrintf(SlDebugLevel_Info, "Setup SumoTool File: %s", m_path.AsChar());
	SiffLoadSet* const loadSet = static_cast<SiffLoadSet*>(m_pEntry->m_resource.m_data);
	if (m_bundlePending != 0 && m_pBundle != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\ResourceHandlerSumoTool.cpp", 279);
		SlDebugPrintf(SlDebugLevel_Info, "Decompress SumoTool File: %s", m_path.AsChar());
		SumoToolUnpackTarget targets[6];
		targets[0].m_pData = &loadSet->m_files[0].m_pData;
		targets[0].m_pSize = &loadSet->m_files[0].m_size;
		targets[0].m_plain = 0;
		targets[1].m_pData = &loadSet->m_files[0].m_pRelocations;
		targets[1].m_pSize = &loadSet->m_files[0].m_relocationSize;
		targets[1].m_plain = 1;
		targets[2].m_pData = &loadSet->m_files[0].m_pGpuData;
		targets[2].m_pSize = &loadSet->m_files[0].m_gpuSize;
		targets[2].m_plain = 1;
		targets[3].m_pData = &loadSet->m_files[1].m_pData;
		targets[3].m_pSize = &loadSet->m_files[1].m_size;
		targets[3].m_plain = 0;
		targets[4].m_pData = &loadSet->m_files[1].m_pRelocations;
		targets[4].m_pSize = &loadSet->m_files[1].m_relocationSize;
		targets[4].m_plain = 1;
		targets[5].m_pData = &loadSet->m_files[1].m_pGpuData;
		targets[5].m_pSize = &loadSet->m_files[1].m_gpuSize;
		targets[5].m_plain = 1;
		for (int i = 0; i < 6; ++i)
		{
			const SumoToolUnpackTarget& target = targets[i];
			const SumoToolPackedFile& file = reinterpret_cast<const SumoToolPackedFile*>(m_pBundle)[i];
			*target.m_pData = 0;
			*target.m_pSize = file.m_size;
			if (file.m_size != 0)
			{
				int flags = 0;
				if (m_async != 0 || target.m_plain != 0)
				{
					flags = 1;
				}
				if (g_pGlobalAllocator == 0)
				{
					g_pGlobalAllocator = GetGlobalAllocator();
				}
				*target.m_pData = static_cast<char*>(g_pGlobalAllocator->Alloc(file.m_size, 1, 1, flags));
				z_stream stream;
				stream.next_in = reinterpret_cast<Bytef*>(m_pBundle + file.m_offset);
				stream.avail_in = file.m_packedSize;
				stream.zalloc = SumoToolResourceLoadEvent_zlAlloc;
				stream.zfree = SumoToolResourceLoadEvent_zlFree;
				stream.opaque = 0;
				stream.avail_out = file.m_size;
				stream.next_out = reinterpret_cast<Bytef*>(*target.m_pData);
				inflateInit_(&stream, "1.2.1", sizeof(stream));
				inflate(&stream, Z_NO_FLUSH);
				inflateEnd(&stream);
			}
		}
		char* const bundle = m_pBundle;
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(bundle, 1);
		m_bundlePending = 0;
	}
	char path[256];
	loadSet->m_state.m_linking = 1;
	m_lock.Lock();
	SiffLoadSetFile& common = loadSet->m_files[0];
	if (common.m_pGpuData != 0)
	{
		sprintf(path, "%s.gpu", m_path.AsChar());
		loadSet->m_textures.RegisterTextureData(reinterpret_cast<unsigned char*>(common.m_pGpuData), path, common.m_gpuSize);
	}
	ConvertFile(common, m_path.AsChar());
	char* const commonData = common.m_pData;
	char* const commonRelocations = common.m_pRelocations;
	if (commonData != 0 && commonRelocations != 0)
	{
		g_SiffLoader_ChunkHandlers.LinkFile(commonData, common.m_size, commonRelocations, common.m_relocationSize, m_async != 0, loadSet, m_path.GetFilename());
		if (common.m_pRelocations != 0)
		{
			char* const relocations = common.m_pRelocations;
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(relocations, 1);
			common.m_pRelocations = 0;
		}
	}
	if (common.m_pGpuData != 0)
	{
		char** gpuData = &common.m_pGpuData;
		SlRenderer::AddRenderTask(this, &SumoToolResourceLoadEvent::UnlinkSumoToolFileGPUData, &gpuData, sizeof(gpuData));
	}
	SiffLoadSetFile& language = loadSet->m_files[1];
	if (language.m_pGpuData != 0)
	{
		sprintf(path, "%s%s.gpu", m_path.AsChar(), GetSumoToolLanguageExtension());
		loadSet->m_textures.RegisterTextureData(reinterpret_cast<unsigned char*>(language.m_pGpuData), path, language.m_gpuSize);
	}
	ConvertFile(language, m_path.AsChar());
	char* const languageData = language.m_pData;
	char* const languageRelocations = language.m_pRelocations;
	if (languageData != 0 && languageRelocations != 0)
	{
		g_SiffLoader_ChunkHandlers.LinkFile(languageData, language.m_size, languageRelocations, language.m_relocationSize, m_async != 0, loadSet, m_path.GetFilename());
		if (language.m_pRelocations != 0)
		{
			char* const relocations = language.m_pRelocations;
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(relocations, 1);
			language.m_pRelocations = 0;
		}
	}
	if (language.m_pGpuData != 0)
	{
		char** gpuData = &language.m_pGpuData;
		SlRenderer::AddRenderTask(this, &SumoToolResourceLoadEvent::UnlinkSumoToolFileGPUData, &gpuData, sizeof(gpuData));
	}
	loadSet->m_state.m_linked = 1;
	m_lock.Unlock();
}

// The event forgets its entry; the rest goes with its members.
SumoToolResourceLoadEvent::~SumoToolResourceLoadEvent()
{
	Reset(0);
}

const char* SumoToolResourceLoadEvent::GetSumoToolLanguageExtension()
{
	switch (SumoPlatform::GetInstance()->m_language)
	{
	case SumoPlatformLanguage_English:
		return "_EN";
	case SumoPlatformLanguage_French:
		return "_FR";
	case SumoPlatformLanguage_German:
		return "_GE";
	case SumoPlatformLanguage_Italian:
		return "_IT";
	case SumoPlatformLanguage_Spanish:
		return "_SP";
	case SumoPlatformLanguage_EnglishUS:
		return "_EN";
	default:
		return "_EN";
	}
}

// A file of the package done (a read finished, or a close done): the last one links the package
// and queues MarkFileAsLoaded on the renderer.
void SumoToolResourceLoadEvent::OnEvent(SlAsyncFileJob* job)
{
	m_lock.Lock();
	if ((job->GetOp() == SlAsyncFileJob::Op_Close && job->GetState() == SlAsyncFileJob::State_Failed) ||
		(job->GetOp() == SlAsyncFileJob::Op_Read && job->GetState() == SlAsyncFileJob::State_Done))
	{
		if (--m_pendingFiles == 0)
		{
			LinkSumoToolFile();
			SlRenderer::AddRenderTask(this, &SumoToolResourceLoadEvent::MarkFileAsLoaded, 0, 0);
		}
	}
	m_lock.Unlock();
}

// The package's files read in stage order (each only when it exists): the compressed bundle (.stz,
// into the event's own buffer; with it every other stage is skipped), then the data (.dat), the
// GPU data (.gpu) and the relocations (.rel), each plain and with the language suffix, into the
// load set. Every file opened is kept for later and read with its buffer aligned to 0x40; true
// when any file was read.
bool SumoToolResourceLoadEvent::LoadNextFile(bool async)
{
	bool loaded = false;
	unsigned int allocFlags = 0;
	m_lock.Lock();
	m_pendingFiles = 0;
	const unsigned int asyncFlag = async ? 1 : 0;
	m_async = asyncFlag;
	while (m_stage < kStage_Done)
	{
		SlStringT<char> path(m_path);
		char** data = 0;
		unsigned int* size = 0;
		SiffLoadSet* loadSet;
		switch (m_stage)
		{
		case kStage_Bundle:
			path += GetSumoToolLanguageExtension();
			path += ".stz";
			data = &m_pBundle;
			size = &m_bundleSize;
			m_bundlePending = 1;
			allocFlags = 1;
			break;
		case kStage_Data:
			path += ".dat";
			loadSet = static_cast<SiffLoadSet*>(m_pEntry->m_resource.m_data);
			data = &loadSet->m_files[0].m_pData;
			size = &loadSet->m_files[0].m_size;
			allocFlags = 0;
			break;
		case kStage_LanguageData:
			path += GetSumoToolLanguageExtension();
			path += ".dat";
			loadSet = static_cast<SiffLoadSet*>(m_pEntry->m_resource.m_data);
			data = &loadSet->m_files[1].m_pData;
			size = &loadSet->m_files[1].m_size;
			allocFlags = 0;
			break;
		case kStage_Gpu:
			path += ".gpu";
			loadSet = static_cast<SiffLoadSet*>(m_pEntry->m_resource.m_data);
			data = &loadSet->m_files[0].m_pGpuData;
			size = &loadSet->m_files[0].m_gpuSize;
			m_bundlePending = 0;
			allocFlags = 1;
			break;
		case kStage_LanguageGpu:
			path += GetSumoToolLanguageExtension();
			path += ".gpu";
			loadSet = static_cast<SiffLoadSet*>(m_pEntry->m_resource.m_data);
			data = &loadSet->m_files[1].m_pGpuData;
			size = &loadSet->m_files[1].m_gpuSize;
			allocFlags = 1;
			break;
		case kStage_Relocations:
			path += ".rel";
			loadSet = static_cast<SiffLoadSet*>(m_pEntry->m_resource.m_data);
			data = &loadSet->m_files[0].m_pRelocations;
			size = &loadSet->m_files[0].m_relocationSize;
			allocFlags = 1;
			break;
		case kStage_LanguageRelocations:
			path += GetSumoToolLanguageExtension();
			path += ".rel";
			loadSet = static_cast<SiffLoadSet*>(m_pEntry->m_resource.m_data);
			data = &loadSet->m_files[1].m_pRelocations;
			size = &loadSet->m_files[1].m_relocationSize;
			allocFlags = 1;
			break;
		}
		SlFileDevice existsDevice = SlFileDevice_Disk;
		if (SlFile::DoesFileExist(path, existsDevice))
		{
			SlDebugPrintf(SlDebugLevel_Info, "Loading SumoTool File: %s", path.AsChar());
			allocFlags |= asyncFlag;
			SlFileDevice device = SlFileDevice_Disk;
			SlFileHandle* handle = SlFile::OpenBinary(path, SlFileHandle::kFlag_Read, device, 2, this);
			const unsigned int fileSize = handle->GetSize();
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			*data = static_cast<char*>(g_pGlobalAllocator->Alloc(fileSize, 64, 1, allocFlags));
			*size = handle->GetSize();
			m_pEntry->m_file = handle;
			m_fileHandles.push_back(handle);
			handle->Read(*data, handle->GetSize(), 0, 0, 0);
			handle->Close(0, 0);
			++m_pendingFiles;
			loaded = true;
			if (m_stage == kStage_Bundle)
			{
				m_stage = kStage_LanguageRelocations;
			}
		}
		++m_stage;
	}
	m_lock.Unlock();
	return loaded;
}

void SumoToolResourceLoadEvent::UnlinkSumoToolFile()
{
	const char* const name = m_pEntry->m_path.AsChar();
	SiffLoadSet* const loadSet = static_cast<SiffLoadSet*>(m_pEntry->m_resource.m_data);
	if (loadSet == 0)
	{
		return;
	}
	// Not in the original, which freed a package still loading under the file thread: its files' jobs are waited for
	// (the last file's handle is the entry's, which may have been deleted since), then, when they linked it, the
	// render tasks they queued, which use the load set and the entry.
	for (int i = 0; i < static_cast<int>(m_fileHandles.size()) - 1; ++i)
	{
		if (m_fileHandles[i] != 0)
		{
			m_fileHandles[i]->WaitForJobs();
		}
	}
	if (m_pEntry->m_file != 0)
	{
		m_pEntry->m_file->WaitForJobs();
	}
	if (loadSet->m_state.m_linked != 0 && m_pEntry->m_ready == 0)
	{
		SlRenderer::FlushQueue(0);
	}
	m_lock.Lock();
	if (m_bundlePending != 0 && m_pBundle != 0)  // a compressed package that was not linked (a read failed)
	{
		delete[] m_pBundle;
		m_pBundle = 0;
		m_bundlePending = 0;
	}
	char path[512];
	if (loadSet->m_files[0].m_pData != 0)
	{
		if (loadSet->m_state.m_linked != 0)
		{
			g_SiffLoader_ChunkHandlers.UnlinkFile(loadSet->m_files[0].m_pData, loadSet->m_files[0].m_size, loadSet);
		}
		delete[] loadSet->m_files[0].m_pData;
		loadSet->m_files[0].m_pData = 0;
	}
	if (loadSet->m_files[0].m_pRelocations != 0)
	{
		delete[] loadSet->m_files[0].m_pRelocations;
		loadSet->m_files[0].m_pRelocations = 0;
	}
	if (loadSet->m_files[0].m_pGpuData != 0)
	{
		sprintf(path, "%s.gpu", name);
		loadSet->m_textures.UnregisterTextureData(path);
		delete[] loadSet->m_files[0].m_pGpuData;
		loadSet->m_files[0].m_pGpuData = 0;
	}
	if (loadSet->m_files[1].m_pData != 0)
	{
		if (loadSet->m_state.m_linked != 0)
		{
			g_SiffLoader_ChunkHandlers.UnlinkFile(loadSet->m_files[1].m_pData, loadSet->m_files[1].m_size, loadSet);
		}
		delete[] loadSet->m_files[1].m_pData;
		loadSet->m_files[1].m_pData = 0;
	}
	if (loadSet->m_files[1].m_pRelocations != 0)
	{
		delete[] loadSet->m_files[1].m_pRelocations;
		loadSet->m_files[1].m_pRelocations = 0;
	}
	if (loadSet->m_files[1].m_pGpuData != 0)
	{
		sprintf(path, "%s%s.gpu", name, GetSumoToolLanguageExtension());
		loadSet->m_textures.UnregisterTextureData(path);
		delete[] loadSet->m_files[1].m_pGpuData;
		loadSet->m_files[1].m_pGpuData = 0;
	}
	delete loadSet;
	for (int i = 0; i < static_cast<int>(m_fileHandles.size()) - 1; ++i)
	{
		if (m_fileHandles[i] != 0)
		{
			SlFile::DeleteHandle(m_fileHandles[i]);
		}
	}
	m_fileHandles.clear();
	m_lock.Unlock();
}
