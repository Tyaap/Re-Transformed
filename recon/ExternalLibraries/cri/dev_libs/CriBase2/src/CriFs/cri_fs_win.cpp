// Some helpers take their result in ESI; they are written
// with ordinary arguments.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <string.h>
#include <windows.h>

// the version banner, kept as data (no code reads it). Name Guessed
extern "C" const char g_criFs_BuildString[] = "\nCRI File System/PCx86 Ver.2.09.02 Build:Mar 12 2009 21:35:56\n\0Append: MSC1400\n"; // 0x00A5D490

struct CriFsWinFile;

extern "C"
{
	// the PC file layer's CriFsIoInterface Exists: whether the path names a file (not a directory)
	int criFsWin_Exists(const char* path, int* result)
	{
		if (path != 0 && result != 0)
		{
			const DWORD attributes = GetFileAttributesA(path);
			if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
				*result = 0;
			else
				*result = 1;
			return 0;
		}
		criErr_NotifyGeneric(0, "E2008081901", -2);
		return -1;
	}

	int criFsWin_DeleteFile(const char* path)
	{
		if (path == 0)
		{
			criErr_NotifyGeneric(0, "E2008091021", -2);
		}
		else
		{
			if (DeleteFileA(path) != 0)
			{
				return 0;
			}
			criErr_Notify2(1, "W2008091031:Can not delete file. (err = %d, path = %s)", GetLastError(), reinterpret_cast<unsigned int>(path));
		}
		return -1;
	}

	// The PC file layer's file object (the CriFsFileHn its CriFsIoInterface functions take, 0x20
	// bytes): the Windows handle, the size taken at open and the sizes of the last read and write
	// (the reads and writes are synchronous). The names are assumed.
	// every directory on the path that is not there yet is made; -1 when one could not be
	int criFsWin_MakeParentDirectories(const char* path)
	{
		char directory[0x208] = { 0 };
		const int length = static_cast<int>(strlen(path));
		if (length < 1)
		{
			return 0;
		}
		directory[0] = path[0];
		for (int i = 1; i < length; ++i)
		{
			if (path[i] == '\\' && path[i - 1] != ':' && GetFileAttributesA(directory) == INVALID_FILE_ATTRIBUTES
				&& CreateDirectoryA(directory, 0) == 0)
			{
				return -1;
			}
			directory[i] = path[i];
		}
		return 0;
	}

	// opened; for anything but reading, a failure has the directories made and tries once more
	HANDLE criFsWin_CreateFile(const char* path, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD disposition,
		DWORD flags, HANDLE templateFile)
	{
		HANDLE file = CreateFileA(path, access, share, security, disposition, flags, templateFile);
		if (file == INVALID_HANDLE_VALUE && access != GENERIC_READ)
		{
			criFsWin_MakeParentDirectories(path);
			file = CreateFileA(path, access, share, security, disposition, flags, templateFile);
		}
		return file;
	}

	struct CriFsWinFile
	{
		HANDLE m_handle;            // +0x00
		long long m_fileSize;       // +0x08
		long long m_readSize;       // +0x10
		long long m_writeSize;      // +0x18
	};

	int criFsWin_CloseFile(CriFsWinFile* file)
	{
		if (file->m_handle != 0)
		{
			CloseHandle(file->m_handle);
			file->m_handle = 0;
		}
		criHn_Free(file);
		return 0;
	}

	// mode: 0 and 4 open or create, 1 create, 2 create new, 3 open existing, 5 truncate.
	// access: 0 read, 1 write, 2 both. Writing makes the parent directories first.
	int criFsWin_OpenFile(const char* path, int mode, int access, CriFsWinFile** result)
	{
		if (path == 0 || result == 0)
		{
			criErr_NotifyGeneric(0, "E2008082750", -2);
			return -1;
		}
		CriFsWinFile* const file = static_cast<CriFsWinFile*>(criHn_Alloc());
		if (file == 0)
		{
			criErr_Notify(0, "E2008070911:Can not allocate file handle. (Increase max_files of CriFsConfiguration.)");
			return -1;
		}
		memset(file, 0, 0x20);
		DWORD disposition = 0;
		DWORD desiredAccess = 0;
		switch (mode)
		{
		case 0:
		case 4:
			disposition = OPEN_ALWAYS;
			break;
		case 1:
			disposition = CREATE_ALWAYS;
			break;
		case 2:
			disposition = CREATE_NEW;
			break;
		case 3:
			disposition = OPEN_EXISTING;
			break;
		case 5:
			disposition = TRUNCATE_EXISTING;
			break;
		}
		switch (access)
		{
		case 0:
			desiredAccess = GENERIC_READ;
			break;
		case 1:
			desiredAccess = GENERIC_WRITE;
			break;
		case 2:
			desiredAccess = GENERIC_READ | GENERIC_WRITE;
			break;
		}
		if (access != 0)
		{
			criFsWin_MakeParentDirectories(path);
		}
		const HANDLE handle = criFsWin_CreateFile(path, desiredAccess, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, disposition, FILE_FLAG_SEQUENTIAL_SCAN, 0);
		file->m_handle = handle;
		if (handle == INVALID_HANDLE_VALUE)
		{
			criErr_Notify2(1, "W2007060101:Can not open file. (err = %d, path = %s)", GetLastError(), reinterpret_cast<unsigned int>(path));
			criFsWin_CloseFile(file);
			return -1;
		}
		DWORD high;
		const DWORD low = GetFileSize(handle, &high);
		if (low == INVALID_FILE_SIZE && GetLastError() != 0)
		{
			criErr_Notify1(0, "E2007060102:Can not get file size. (err = %d)", GetLastError());
			criFsWin_CloseFile(file);
			return -1;
		}
		file->m_fileSize = (static_cast<long long>(high) << 32) | low;
		*result = file;
		return 0;
	}

	int criFsWin_GetFileSize(CriFsWinFile* file, long long* size)
	{
		*size = file->m_fileSize;
		return 0;
	}

	// the file layer's IsReadComplete and IsWriteComplete (the linker folds the two): reads and
	// writes finish at once
	int criFsWin_IsReadComplete(CriFsWinFile*, int* result)
	{
		*result = 1;
		return 0;
	}

	int criFsWin_IsWriteComplete(CriFsWinFile*, int* result)
	{
		*result = 1;
		return 0;
	}

	int criFsWin_GetReadSize(CriFsWinFile* file, long long* size)
	{
		*size = file->m_readSize;
		return 0;
	}

	int criFsWin_GetWriteSize(CriFsWinFile* file, long long* size)
	{
		*size = file->m_writeSize;
		return 0;
	}

	// the file layer's Flush: writes the file's buffers out (CRI 2.68 calls it criFsIoWin_Flush)
	int criFsWin_Flush(CriFsWinFile* file)
	{
		if (FlushFileBuffers(file->m_handle) == 0)
		{
			criErr_Notify1(0, "E2007060105:Failed to flush file buffers. (err = %d)", GetLastError());
			return -1;
		}
		return 0;
	}

	// the file layer's GetNativeFileHandle: the Windows handle, when asked for
	int criFsWin_GetNativeFileHandle(CriFsWinFile* file, void** native)
	{
		if (native != 0)
		{
			*native = file->m_handle;
		}
		return 0;
	}

	// the file pointer moved; the new position (the result in ESI) when asked for
	int criFsWin_Seek(void* file, long low, unsigned long high, unsigned long method, unsigned long* position)
	{
		LONG highPart = static_cast<LONG>(high);
		const DWORD lowPart = SetFilePointer(file, low, &highPart, method);
		if (lowPart == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
		{
			return 0;
		}
		if (position != 0)
		{
			position[0] = lowPart;
			position[1] = static_cast<unsigned long>(highPart);
		}
		return 1;
	}
}

// a file renamed (the original's warning text says delete)
int criFsWin_MoveFile(const char* oldPath, const char* newPath)
{
	if (oldPath == 0 || newPath == 0)
	{
		criErr_NotifyGeneric(0, "E2008091022", -2);
	}
	else
	{
		if (MoveFileA(oldPath, newPath) != 0)
		{
			return 0;
		}
		criErr_NotifyAll(1, "W2008091032:Can not delete file. (err = %d, old_path = %s, new_path = %s)", GetLastError(),
			reinterpret_cast<unsigned int>(oldPath), const_cast<char*>(newPath));
	}
	return -1;
}

// the file layer's Read: at most the smaller size, stopping at the end of the file
int criFsWin_Read(CriFsWinFile* file, long long offset, long long readSize, void* buffer, long long bufferSize)
{
	file->m_readSize = 0;
	long long size = bufferSize <= readSize ? bufferSize : readSize;
	const long long left = file->m_fileSize - offset;
	if (left <= size)
	{
		size = left;
	}
	if (size > 0)
	{
		criFsWin_Seek(file->m_handle, static_cast<long>(offset), static_cast<unsigned long>(static_cast<unsigned long long>(offset) >> 32), FILE_BEGIN, 0);
		DWORD done;
		if (ReadFile(file->m_handle, buffer, static_cast<DWORD>(size), &done, 0) == 0)
		{
			criErr_Notify1(1, "W2007060103:Reading error occurred. (err = %d)", GetLastError());
			file->m_readSize = -1;
			return -1;
		}
		file->m_readSize = done;
	}
	return 0;
}

// the file layer's Write: the file grows when the write ends past its end
int criFsWin_Write(CriFsWinFile* file, long long offset, long long writeSize, const void* buffer, long long bufferSize)
{
	file->m_writeSize = 0;
	const long long size = bufferSize <= writeSize ? bufferSize : writeSize;
	if (size <= 0)
	{
		return 0;
	}
	criFsWin_Seek(file->m_handle, static_cast<long>(offset), static_cast<unsigned long>(static_cast<unsigned long long>(offset) >> 32), FILE_BEGIN, 0);
	DWORD done;
	if (WriteFile(file->m_handle, buffer, static_cast<DWORD>(size), &done, 0) == 0)
	{
		criErr_Notify1(1, "W2007060104:Writing error occurred. (err = %d)", GetLastError());
		file->m_writeSize = -1;
		return -1;
	}
	file->m_writeSize = done;
	const long long end = offset + done;
	file->m_fileSize = end <= file->m_fileSize ? file->m_fileSize : end;
	return 0;
}

// the file cut or grown to the size
int criFsWin_ResizeFile(CriFsWinFile* file, long long size)
{
	criFsWin_Seek(file->m_handle, static_cast<long>(size), static_cast<unsigned long>(static_cast<unsigned long long>(size) >> 32), FILE_BEGIN, 0);
	if (SetEndOfFile(file->m_handle) == 0)
	{
		criErr_Notify1(0, "E2007060105:Can not resize file. (err = %d)", GetLastError());
		return -1;
	}
	file->m_fileSize = size;
	return 0;
}

// The PC file layer's CriFsIoInterface (0x00BBEC38, 15 slots). Nothing in the exe reads it: the
// game opens its files itself. The member and table names are assumed (CRI 2.68 order).
struct CriFsIoInterface
{
	int (*m_exists)(const char* path, int* result);
	int (*m_remove)(const char* path);
	int (*m_rename)(const char* oldPath, const char* newPath);
	int (*m_open)(const char* path, int mode, int access, CriFsWinFile** result);
	int (*m_close)(CriFsWinFile* file);
	int (*m_getFileSize)(CriFsWinFile* file, long long* size);
	int (*m_read)(CriFsWinFile* file, long long offset, long long readSize, void* buffer, long long bufferSize);
	int (*m_isReadComplete)(CriFsWinFile* file, int* result);
	int (*m_getReadSize)(CriFsWinFile* file, long long* size);
	int (*m_write)(CriFsWinFile* file, long long offset, long long writeSize, const void* buffer, long long bufferSize);
	int (*m_isWriteComplete)(CriFsWinFile* file, int* result);
	int (*m_getWriteSize)(CriFsWinFile* file, long long* size);
	int (*m_flush)(CriFsWinFile* file);
	int (*m_resize)(CriFsWinFile* file, long long size);
	int (*m_getNativeFileHandle)(CriFsWinFile* file, void** native);
};

extern CriFsIoInterface g_criFsWin_Interface = {
	&criFsWin_Exists, &criFsWin_DeleteFile, &criFsWin_MoveFile, &criFsWin_OpenFile, &criFsWin_CloseFile,
	&criFsWin_GetFileSize, &criFsWin_Read, &criFsWin_IsReadComplete, &criFsWin_GetReadSize, &criFsWin_Write,
	&criFsWin_IsWriteComplete, &criFsWin_GetWriteSize, &criFsWin_Flush, &criFsWin_ResizeFile,
	&criFsWin_GetNativeFileHandle };
