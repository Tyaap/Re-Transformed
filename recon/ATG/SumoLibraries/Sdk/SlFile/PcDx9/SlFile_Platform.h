#pragma once
#include "SlCore/Common/SlStringT.h"

class SlFileDirectory;
class SlThreadCreationParams;

class SlFile_Platform
{
public:
	static void AdjustThreadDefaults(SlThreadCreationParams& params);  // called by SlFile::Init
	static void AdjustThreadDefaults_Traverse(SlThreadCreationParams& params);
	static void Init();  // 0x0060BE10
	static void Shutdown();  // 0x0060BE30
	static SlStringT<char> GetDeviceString(SlFileDevice device);  // 0x0060BE60
	static void BuildDirectoryCache(SlFileDirectory** cache, SlFileDevice device);  // 0x0060C3D0
	static SlStringT<char> m_sRootDeviceString;  // 0x00BC5E3C
};
