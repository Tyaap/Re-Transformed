#pragma once
// The settings, read from Documents\SART\settings.xml (a function-local static, with its guard). The names are the
// XML's.
#include "SlCore/Common/SlStringT.h"
#include <guiddef.h>

class SlXMLAttribute;
class SlAnimManagerInitParams;
struct SlDisplayInitParams;
struct SlEngineAllocatorParams;
struct SlRendererInitParams;
struct SlResourceDatabaseInitParams;
struct SlSceneManagerSettings;

class PcGameSettings
{
public:
	// m_fullscreen ("fullscreen") and m_language ("language"; Platform keeps the platform's). Guessed: the names.
	enum
	{
		kScreenMode_Windowed = 0,
		kScreenMode_Exclusive = 1,
		kScreenMode_Desktop = 2
	};
	enum
	{
		kLanguage_English = 0,
		kLanguage_French = 1,
		kLanguage_German = 2,
		kLanguage_Italian = 3,
		kLanguage_Spanish = 4,
		kLanguage_Platform = 0xFFFFFFFF
	};

	PcGameSettings()
	{
		SetDefaults();
	}

	~PcGameSettings()
	{
	}

	void SetDefaults();  // 0x00416AF0
	int ReadXml(SlXMLAttribute* root);  // 0x00416C50
	int Load();  // 0x00417230
	void ApplyEnvironment(); // not in the original game: SART_* environment overrides (automated tests)

	unsigned int m_width; // +0x00
	unsigned int m_height; // +0x04
	unsigned int m_bpp; // +0x08
	unsigned int m_refresh; // +0x0C "refresh": the full screen refresh rate (not in the original, which ran at 60 Hz:
	//   0, the default, the desktop's)
	unsigned int m_fullscreen; // +0x10 0 windowed, 2 desktop, else exclusive
	union
	{
		GUID m_deviceGuid; // +0x14
		int m_deviceGuidWords[4];
	};
	unsigned int m_waterLevel; // +0x24
	unsigned int m_textureLevel; // +0x28
	unsigned int m_modelLevel; // +0x2C
	unsigned int m_shadowLevel; // +0x30
	unsigned int m_ambientOcclusion; // +0x34
	unsigned int m_antialias; // +0x38
	unsigned int m_motionBlur; // +0x3C
	unsigned int m_screenSplash; // +0x40
	unsigned int m_vsync; // +0x44
	unsigned int m_language; // +0x48 -1 keeps the platform's
	// Not from the original game: the uncapped frame rate work, <framerate> in settings.xml. The defaults are 0 and
	// 240 (no frame limit but vsync, a 240 Hz simulation); 60 and 60 play like the original.
	unsigned int m_maxFps; // "maxfps": the most frames a second (60 the original; 0 no limit but vsync; under 30: 30)
	unsigned int m_simRate; // "simrate": the simulation rate, 60 (the original), 120 or 240; 0 auto (240, stepped down)
	// from the two above (or SART_UNCAPPED, SART_FRAMECAP): frames on their own timeline, and their limit
	unsigned int m_uncapped;
	unsigned int m_frameCap;
	// Not from the original game: "ssaoquality" in <options> (SART_SSAOQUALITY): 0 the original's half size ambient
	// occlusion, 1 (the default) full size with a depth-aware blur (SlSceneSSAOTask::s_quality)
	unsigned int m_ssaoQuality;
};

GUID* PcGameSettings_ParseGuid(GUID* out, SlStringT<char> text);  // 0x00416B60
void PcGameSettings_ApplyToEngine(SlRendererInitParams& renderer, SlDisplayInitParams& display, SlAnimManagerInitParams& animation, SlResourceDatabaseInitParams& resources, SlEngineAllocatorParams& allocators, SlSceneManagerSettings& scene);
