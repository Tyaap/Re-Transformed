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
struct SlSceneManagerInitParams;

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

	// 0, the default: the screen mode's (not in the original, which had 1280x720: the desktop's size in full screen,
	// kDefaultWindowWidth x kDefaultWindowHeight in a window)
	unsigned int m_width; // +0x00
	unsigned int m_height; // +0x04
	static const unsigned int kDefaultWindowWidth = 1920;
	static const unsigned int kDefaultWindowHeight = 1080;
	unsigned int m_bpp; // +0x08
	unsigned int m_refresh; // +0x0C "refresh": the full screen refresh rate (not in the original, which ran at 60 Hz:
	//   0, the default, the desktop's)
	unsigned int m_fullscreen; // +0x10 0 windowed, 2 desktop, else exclusive
	union
	{
		GUID m_deviceGuid; // +0x14
		int m_deviceGuidWords[4];
	};
	unsigned int m_waterLevel; // +0x24 unused in the original; here the water grid's finest level (2 the original's, 3, the
	//   default, one level finer, 1 and 0 one and two levels coarser: Water13Renderable_Platform::s_maxLodDrop)
	unsigned int m_textureLevel; // +0x28 unused in the original; here the mip levels textures load (2 all, the original's,
	//   1 and 0 half and quarter size: g_SlTexture_Platform_skipMips)
	unsigned int m_modelLevel; // +0x2C 0 the split screen track files, else the full ones (in the original 1 and 2 were
	//   the same); not in the original: 2 also the full track in split screen and every car's detailed
	//   model (GameDataLoader::ms_bestModels), 1 the original's choice, 3 (the default) as 2 and every model in its most detailed version
	//   at any distance (SlModel::s_fullDetail)
	// 0 to 2 the original's; not in the original: 3 to kMostShadowLevel, level 2's shadows from a texture twice as wide
	// for each step past 2 (2048 for 3, up to 16384 for 6, as far as the device and its memory allow)
	unsigned int m_shadowLevel; // +0x30
	static const unsigned int kMostShadowLevel = 6;
	// not in the original: "shadows", "ambientocclusion", "reflections" and "globalillumination" in <raytracing> in <graphics>, how well they are traced
	// (SlRayTracedLighting::s_shadows and so on; 0 not, as all are unless "enabled" there is 1), which then take the place of the settings above and below (PcGameSettings_ApplyRayTracing)
	unsigned int m_rayTracedShadows;
	unsigned int m_rayTracedOcclusion;
	unsigned int m_rayTracedReflections;
	unsigned int m_rayTracedBounced;
	unsigned int m_shadowQuality; // not in the original: "shadowquality" in <graphics>, 0 to 2 (the default), SlScenePSSMTask::s_quality
	unsigned int m_shadowBlur; // not in the original: "shadowblur" in <graphics>, 0 none, 1 to 4 from sharp to
	//   soft (2 the default), the same in every split, SlScenePSSMMaskTask::s_blur
	unsigned int m_ambientOcclusion; // +0x34 0 off, 1 on (the original's); not in the original: 2 full size, blurred
	//   by depth, 3 (the default) from the horizons over a wider radius (SlSceneSSAOTask::s_quality)
	unsigned int m_antialias; // +0x38 0 off, 1 FXAA (the original's); not in the original: 2 to 4, SlAntiAliasingMode
	// Not from the original game: "upscaler" in <graphics>, SlUpscaling::s_upscaler (0, the default, none; 1 FSR, 2 DLSS, 3 XeSS,
	// which take the anti-aliasing's place), and "renderscale", the scene's width and height in percent of the screen's (100)
	unsigned int m_upscaler;
	unsigned int m_renderScale;
	unsigned int m_reflections; // not in the original: "reflections" in <graphics>, WaterReflections::s_level and SlScreenShine::s_enabled
	unsigned int m_motionBlur; // +0x3C
	unsigned int m_screenSplash; // +0x40
	unsigned int m_vsync; // +0x44 not in the original: read from <screenmode> (then <options>, the original's place)
	unsigned int m_language; // +0x48 -1 keeps the platform's
	// Not from the original game: the uncapped frame rate work. "physicsrate" in <settings>: the physics ticks to
	// each of the original's 60 Hz updates, 1 to 8 (4, the default: 240 Hz; 1 the original's physics), set as
	// SeTickRate::g_rate (SART_SIMRATE, in Hz, overrides it: SeApp::RunTickGroupFrame)
	unsigned int m_physicsRate;
	unsigned int m_maxFps; // "maxfps" in <screenmode>: the most frames a second (0, the default: no limit but vsync)
	// the frame limit (m_maxFps; SART_FRAMECAP overrides it)
	unsigned int m_frameCap;
	// Not from the original game: "texturefilter" in <graphics>, the anisotropic filtering of textures in steps (0, the
	// default and the original's: as each material asks; 1 to 4, at least 2x, 4x, 8x and 16x:
	// g_SlMaterialRegistration_Platform_anisotropySetting)
	unsigned int m_anisotropy;
	// Not from the original game: "skipintro" in <settings>, nonzero to start without the logo and attract movies
	// (cStartup::ms_skipIntro); 0, the default, plays them
	unsigned int m_skipIntro;
	// not in the original: <splitscreendirection>, two players' views: 0 one above the other, 1 side by side (CameraManager::ms_splitScreen)
	unsigned int m_splitScreen;
	// Not from the original game: "vulkan" in <screenmode>, nonzero for Direct3D 9 on Vulkan (DXVK, linked into the
	// game; g_SlDisplay_Vulkan), the system's Direct3D 9 when Vulkan can't be used; 0, the default, the system's
	unsigned int m_vulkan;
	// Not from the original game: "resizablebar" in <settings>, nonzero, the default, to let the Vulkan renderer's
	// dynamic buffers use Resizable BAR (g_SlDisplay_VulkanResizableBar): write-combined, DXVK's default; 0 keeps them in
	// cached system memory, as DXVK's profile for this exe does
	unsigned int m_resizableBar;
	// Not from the original game: "lowlatency" in <settings>, an SlLatencySetting: nonzero to hold each frame until the
	// GPU is ready for it (g_SlDisplay_LowLatency), by the driver's method by default; 0 builds frames ahead
	unsigned int m_lowLatency;
};

GUID* PcGameSettings_ParseGuid(GUID* out, SlStringT<char> text);  // 0x00416B60
void PcGameSettings_ApplyToEngine(SlRendererInitParams& renderer, SlDisplayInitParams& display, SlAnimManagerInitParams& animation,
	SlResourceDatabaseInitParams& resources, SlEngineAllocatorParams& allocators, SlSceneManagerInitParams& scene);
// not in the original: once the device is made, and so known to trace rays or not
void PcGameSettings_ApplyRayTracing();
