// The settings the player keeps in Documents\SART\settings.xml, and what they set in the
// application and in the libraries' init parameters when the window manager opens.
#include "PcGameSettings.h"
#include "SeCore/Common/SeApp.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "SlPhysics/Common/SlXMLFileLoader.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "SlAnimation/Common/SlEngineInitParams.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/Common/SlRendererInitCommand.h"
#include "SlSceneManager/Common/SlSceneManagerInitParams.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoPlatformLanguage.h"
#include "SlPhysics/Common/SlXml.h"
#include "SeCore/Common/SeGlobalNodeStateDirtyFlags_v2.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlSceneManager/Common/SlAntiAliasing.h"
#include "ExternalLibraries/dxvk/SlLatency.h"
#include "SlSceneManager/Common/SlRayTracedLighting.h"
#include "SlSceneManager/Common/SlScreenShine.h"
#include "ExternalLibraries/dxvk/SlRayTracing.h"
#include "SlSceneManager/Common/SlUpscaling.h"
#include "SlSceneManager/Common/SlSceneSSAOTask.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include "SlSceneManager/Common/SlScenePSSMMaskTask.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "SlRender/PcDx9/SlMaterialRegistration_Platform.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include "Libraries/Water/Common/WaterReflections.h"
#include "Libraries/Race/Source/Frontend/cStartup.h"
#include "SlRender/PcDx9/SlHdr.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/Race/Source/GameDataLoader.h"
#include "SeCore/Common/SeTickRate.h"
#include <shlobj.h>
#include <shlwapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

void PcGameSettings::SetDefaults()
{
	const SeApp* const app = SeApp::ms_pSingleton;
	m_width = app->m_settings.m_width;
	m_height = app->m_settings.m_height;
	m_bpp = 32;
	m_refresh = 0;  // not the original's 60: the desktop's rate
	m_fullscreen = app->m_settings.m_windowed == 0;
	m_deviceGuidWords[0] = 0;
	m_deviceGuidWords[1] = 0;
	m_deviceGuidWords[2] = 0;
	m_deviceGuidWords[3] = 0;
	m_waterLevel = 3;  // not the original's 2: one level finer
	m_textureLevel = 2;
	m_modelLevel = 3;
	m_shadowLevel = 3;  // not the original's 2: a shadow map twice as large
	m_shadowQuality = 2;
	m_shadowBlur = 2;
	m_rayTracedShadows = 0;
	m_rayTracedOcclusion = 0;
	m_rayTracedReflections = 0;
	m_rayTracedBounced = 0;
	m_ambientOcclusion = 3;  // not the original's 1: full size, from the horizons
	m_reflections = 1;
	m_antialias = kSlAntiAliasing_SMAA;  // (the original's: 1, FXAA)
	m_upscaler = kSlUpscaler_Off;
	m_renderScale = SlUpscaling::kFullScale;
	m_motionBlur = 0;  // not the original's 1
	m_screenSplash = 1;
	m_vsync = 1;
	m_language = kLanguage_Platform;
	// not in the original: the physics at 4 ticks to the 60 Hz update (240 Hz)
	m_physicsRate = SeTickRate::kDefaultRate / SeTickRate::kBaseRate;
	// not the original's 60: no frame limit beyond vsync
	m_maxFps = 0;
	m_anisotropy = 4;  // at least 16x
	m_frameCap = 0;
	m_skipIntro = 0;
	m_splitScreen = 0;
	// not in the original: Direct3D 9 on Vulkan (DXVK) unless <vulkan> says 0
	m_vulkan = 1;
	m_resizableBar = 1;
	m_lowLatency = kSlLatency_Driver;
}

// "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx", zeroes where the text has none
GUID* PcGameSettings_ParseGuid(GUID* out, SlStringT<char> text)
{
	memset(out, 0, sizeof(*out));
	unsigned int parts[11];
	sscanf_s(text.AsChar(), "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
		&parts[0], &parts[1], &parts[2], &parts[3], &parts[4], &parts[5],
		&parts[6], &parts[7], &parts[8], &parts[9], &parts[10]);
	out->Data1 = parts[0];
	out->Data2 = static_cast<unsigned short>(parts[1]);
	out->Data3 = static_cast<unsigned short>(parts[2]);
	out->Data4[0] = static_cast<unsigned char>(parts[3]);
	out->Data4[1] = static_cast<unsigned char>(parts[4]);
	out->Data4[2] = static_cast<unsigned char>(parts[5]);
	out->Data4[3] = static_cast<unsigned char>(parts[6]);
	out->Data4[4] = static_cast<unsigned char>(parts[7]);
	out->Data4[5] = static_cast<unsigned char>(parts[8]);
	out->Data4[6] = static_cast<unsigned char>(parts[9]);
	out->Data4[7] = static_cast<unsigned char>(parts[10]);
	return out;
}

int PcGameSettings::ReadXml(SlXMLAttribute* root)
{
	SlXMLAttribute* const settings = root->FindChildConst("settings");
	if (settings != 0)
	{
		Deserialise(settings, "language", &m_language, 0.0f, 10000.0f, 1.0f);
		// not in the original: start without the logo and attract movies
		Deserialise(settings, "skipintro", &m_skipIntro, 0.0f, 1.0f, 1.0f);
		// not in the original: two players' views side by side
		Deserialise(settings, "splitscreendirection", &m_splitScreen, 0.0f, 1.0f, 1.0f);
		// not in the original: the physics ticks to each 60 Hz update
		Deserialise(settings, "physicsrate", &m_physicsRate, 1.0f, static_cast<float>(SeTickRate::kMaxRate / SeTickRate::kBaseRate), 1.0f);
	}

	SlXMLAttribute* const device = root->FindChildConst("device");
	if (device != 0)
	{
		SlXMLAttribute* const guid = device->FindChildConst("guid");
		if (guid != 0)
		{
			SlStringT<char> text;
			text = guid->m_value;
			guid->m_type = SlXMLAttributeType_String;
			guid->m_pData = &text;
			GUID parsed;
			m_deviceGuid = *PcGameSettings_ParseGuid(&parsed, text);
		}
	}

	SlXMLAttribute* const screenMode = root->FindChildConst("screenmode");
	if (screenMode != 0)
	{
		Deserialise(screenMode, "width", &m_width, 0.0f, 10000.0f, 1.0f);
		Deserialise(screenMode, "height", &m_height, 0.0f, 10000.0f, 1.0f);
		Deserialise(screenMode, "bpp", &m_bpp, 0.0f, 10000.0f, 1.0f);
		Deserialise(screenMode, "refresh", &m_refresh, 0.0f, 10000.0f, 1.0f);
		Deserialise(screenMode, "maxfps", &m_maxFps, 0.0f, 1000000.0f, 1.0f);
		Deserialise(screenMode, "fullscreen", &m_fullscreen, 0.0f, 10000.0f, 1.0f);
		// not in the original: Direct3D 9 on Vulkan (DXVK)
		Deserialise(screenMode, "vulkan", &m_vulkan, 0.0f, 1.0f, 1.0f);

		// not in the original: HDR output (SlHdr.h)
		SlXMLAttribute* const hdr = screenMode->FindChildConst("hdr");
		if (hdr != 0)
		{
			Deserialise(hdr, "enabled", &SlHdr::s_output, 0.0f, static_cast<float>(kSlHdr_Auto), 1.0f);
			SlHdr::s_output = SlHdr::s_output != 0 ? kSlHdr_Auto : kSlHdr_Off;  // (one kind alone: SART_HDROUTPUT)
			Deserialise(hdr, "peak", &SlHdr::s_peak, 0.0f, 10000.0f, 1.0f);
			Deserialise(hdr, "white", &SlHdr::s_white, 80.0f, 1000.0f, 1.0f);
			Deserialise(hdr, "hudwhite", &SlHdr::s_hudWhite, 80.0f, 1000.0f, 1.0f);
		}
	}

	// not in the original: in <settings>. Builds up to 330 had them in <screenmode>: they are still read there, and <settings> wins.
	SlXMLAttribute* const latencyParents[] = { screenMode, settings };
	for (unsigned int i = 0; i < sizeof(latencyParents) / sizeof(latencyParents[0]); ++i)
	{
		if (latencyParents[i] != 0)
		{
			Deserialise(latencyParents[i], "lowlatency", &m_lowLatency, 0.0f, static_cast<float>(kSlLatency_Count - 1), 1.0f);
			Deserialise(latencyParents[i], "resizablebar", &m_resizableBar, 0.0f, 1.0f, 1.0f);
		}
	}

	// not in the original (which has them in <setup> and <options>): the graphics settings together in <graphics>. The
	// original's sections are still read, and <graphics> wins.
	const char* const sections[] = { "setup", "options", "graphics" };
	for (unsigned int i = 0; i < sizeof(sections) / sizeof(sections[0]); ++i)
	{
		SlXMLAttribute* const graphics = root->FindChildConst(sections[i]);
		if (graphics == 0)
		{
			continue;
		}
		Deserialise(graphics, "waterlevel", &m_waterLevel, 0.0f, 10000.0f, 1.0f);
		Deserialise(graphics, "texturelevel", &m_textureLevel, 0.0f, 10000.0f, 1.0f);
		Deserialise(graphics, "modellevel", &m_modelLevel, 0.0f, 10000.0f, 1.0f);
		Deserialise(graphics, "shadowlevel", &m_shadowLevel, 0.0f, 10000.0f, 1.0f);
		Deserialise(graphics, "ambientocclusion", &m_ambientOcclusion, 0.0f, 3.0f, 1.0f);
		Deserialise(graphics, "antialias", &m_antialias, 0.0f, static_cast<float>(kSlAntiAliasing_Count - 1), static_cast<float>(kSlAntiAliasing_SMAA));
		Deserialise(graphics, "motionblur", &m_motionBlur, 0.0f, 4.0f, 1.0f);  // (not the original's 0 or 1)
		Deserialise(graphics, "screensplash", &m_screenSplash, 0.0f, 1.0f, 1.0f);
		// not in the original: how the shadows are drawn, whatever their texture's size, the water's reflections and the
		// anisotropic filtering of textures
		Deserialise(graphics, "shadowblur", &m_shadowBlur, 0.0f, 4.0f, 1.0f);
		Deserialise(graphics, "shadowquality", &m_shadowQuality, 0.0f, static_cast<float>(SlScenePSSMTask::kMostQuality), 1.0f);
		Deserialise(graphics, "reflections", &m_reflections, 0.0f, 1.0f, 1.0f);
		// and the scene drawn smaller or larger than the screen
		Deserialise(graphics, "upscaler", &m_upscaler, 0.0f, static_cast<float>(kSlUpscaler_Count - 1), 1.0f);
		Deserialise(graphics, "renderscale", &m_renderScale, static_cast<float>(SlUpscaling::kLeastScale), static_cast<float>(SlUpscaling::kMostScale), 1.0f);
		Deserialise(graphics, "texturefilter", &m_anisotropy, 0.0f, 4.0f, 1.0f);
	}

	// not in the original: what is traced as rays instead, in <graphics>: nothing unless "enabled" is 1, then each as well as it can
	// be where its own level is left out. Builds up to 330 had <raytracing> beside <graphics>, without "enabled" and with each off where
	// it is left out: one there is still read so, when <graphics> has none. (SART_RAYTRACEDSHADOWS and so on need no "enabled".)
	SlXMLAttribute* const graphicsSection = root->FindChildConst("graphics");
	SlXMLAttribute* rayTracing = graphicsSection != 0 ? graphicsSection->FindChildConst("raytracing") : 0;
	unsigned int rayTracingEnabled = 0;
	if (rayTracing != 0)
	{
		m_rayTracedShadows = SlRayTracedLighting::kMostShadows;
		m_rayTracedOcclusion = SlRayTracedLighting::kMostOcclusion;
		m_rayTracedReflections = SlRayTracedLighting::kMostReflections;
		m_rayTracedBounced = SlRayTracedLighting::kMostBounced;
	}
	else
	{
		rayTracing = root->FindChildConst("raytracing");
		rayTracingEnabled = 1;
	}
	if (rayTracing != 0)
	{
		Deserialise(rayTracing, "enabled", &rayTracingEnabled, 0.0f, 1.0f, 1.0f);
		Deserialise(rayTracing, "shadows", &m_rayTracedShadows, 0.0f, static_cast<float>(SlRayTracedLighting::kMostShadows), 1.0f);
		Deserialise(rayTracing, "ambientocclusion", &m_rayTracedOcclusion, 0.0f, static_cast<float>(SlRayTracedLighting::kMostOcclusion), 1.0f);
		Deserialise(rayTracing, "reflections", &m_rayTracedReflections, 0.0f, static_cast<float>(SlRayTracedLighting::kMostReflections), 1.0f);
		Deserialise(rayTracing, "globalillumination", &m_rayTracedBounced, 0.0f, static_cast<float>(SlRayTracedLighting::kMostBounced), 1.0f);
	}
	if (rayTracingEnabled == 0)
	{
		m_rayTracedShadows = 0;
		m_rayTracedOcclusion = 0;
		m_rayTracedReflections = 0;
		m_rayTracedBounced = 0;
	}

	// the original's place for vsync; not in the original: with the other display settings in <screenmode>, which wins
	SlXMLAttribute* const options = root->FindChildConst("options");
	if (options != 0)
	{
		Deserialise(options, "vsync", &m_vsync, 0.0f, 1.0f, 1.0f);
	}
	if (screenMode != 0)
	{
		Deserialise(screenMode, "vsync", &m_vsync, 0.0f, 1.0f, 1.0f);
	}

	// not in the original: frames are always off the ticks' timeline, limited to maxfps
	m_frameCap = m_maxFps;
	return 1;
}

namespace
{
	// an unsigned value from the environment (automated test runs, tests\run_game_tests.bat); false if unset
	bool PcGameSettings_EnvUInt(const char* name, unsigned int& value)
	{
		char text[32];
		const DWORD length = GetEnvironmentVariableA(name, text, sizeof(text));
		if (length == 0 || length >= sizeof(text))
		{
			return false;
		}
		value = static_cast<unsigned int>(strtoul(text, 0, 10));
		return true;
	}
}

// Not in the original game: settings from the environment override settings.xml, so an automated run can pick the
// frame-rate mode and a window without touching the player's file. SART_FRAMECAP (the frame limit, 0 none) and
// SART_VSYNC override what <maxfps>/<vsync> give (SART_SIMRATE, read by SeApp, overrides <physicsrate>);
// SART_WINDOWED=WIDTHxHEIGHT runs in a window of that size. SART_WATERLEVEL, SART_TEXTURELEVEL, SART_TEXTUREFILTER,
// SART_MODELLEVEL, SART_SPLITSCREENDIRECTION, SART_SHADOWLEVEL, SART_SHADOWQUALITY, SART_SHADOWBLUR, SART_MOTIONBLUR, SART_AMBIENTOCCLUSION, SART_REFLECTIONS,
// SART_ANTIALIAS, SART_UPSCALER, SART_RENDERSCALE, SART_VULKAN, SART_RESIZABLEBAR and SART_LOWLATENCY override the settings of
// those names, SART_RAYTRACEDSHADOWS, SART_RAYTRACEDOCCLUSION, SART_RAYTRACEDREFLECTIONS
// and SART_RAYTRACEDGI those in <raytracing>, SART_HDROUTPUT, SART_HDRPEAK, SART_HDRWHITE
// and SART_HDRHUDWHITE those in <hdr>. SART_DITHER=0 leaves the final picture as the original's, without dithering (for comparisons; there is
// no setting).
void PcGameSettings::ApplyEnvironment()
{
	PcGameSettings_EnvUInt("SART_FRAMECAP", m_frameCap);
	PcGameSettings_EnvUInt("SART_VSYNC", m_vsync);
	PcGameSettings_EnvUInt("SART_MOTIONBLUR", m_motionBlur);
	PcGameSettings_EnvUInt("SART_AMBIENTOCCLUSION", m_ambientOcclusion);
	PcGameSettings_EnvUInt("SART_REFLECTIONS", m_reflections);
	PcGameSettings_EnvUInt("SART_ANTIALIAS", m_antialias);
	PcGameSettings_EnvUInt("SART_WATERLEVEL", m_waterLevel);
	PcGameSettings_EnvUInt("SART_TEXTURELEVEL", m_textureLevel);
	PcGameSettings_EnvUInt("SART_TEXTUREFILTER", m_anisotropy);
	PcGameSettings_EnvUInt("SART_MODELLEVEL", m_modelLevel);
	PcGameSettings_EnvUInt("SART_SPLITSCREENDIRECTION", m_splitScreen);
	PcGameSettings_EnvUInt("SART_SHADOWLEVEL", m_shadowLevel);
	PcGameSettings_EnvUInt("SART_SHADOWQUALITY", m_shadowQuality);
	PcGameSettings_EnvUInt("SART_SHADOWBLUR", m_shadowBlur);
	PcGameSettings_EnvUInt("SART_RAYTRACEDSHADOWS", m_rayTracedShadows);
	PcGameSettings_EnvUInt("SART_RAYTRACEDOCCLUSION", m_rayTracedOcclusion);
	PcGameSettings_EnvUInt("SART_RAYTRACEDREFLECTIONS", m_rayTracedReflections);
	PcGameSettings_EnvUInt("SART_RAYTRACEDGI", m_rayTracedBounced);
	unsigned int dither = 1;
	PcGameSettings_EnvUInt("SART_DITHER", dither);
	SlSceneTonalBloomColourGradingTask::s_dither = dither != 0;
	PcGameSettings_EnvUInt("SART_UPSCALER", m_upscaler);
	PcGameSettings_EnvUInt("SART_RENDERSCALE", m_renderScale);
	PcGameSettings_EnvUInt("SART_VULKAN", m_vulkan);
	PcGameSettings_EnvUInt("SART_HDROUTPUT", SlHdr::s_output);
	PcGameSettings_EnvUInt("SART_HDRPEAK", SlHdr::s_peak);
	PcGameSettings_EnvUInt("SART_HDRWHITE", SlHdr::s_white);
	PcGameSettings_EnvUInt("SART_HDRHUDWHITE", SlHdr::s_hudWhite);
	PcGameSettings_EnvUInt("SART_RESIZABLEBAR", m_resizableBar);
	PcGameSettings_EnvUInt("SART_LOWLATENCY", m_lowLatency);
	char text[32];
	const DWORD length = GetEnvironmentVariableA("SART_WINDOWED", text, sizeof(text));
	if (length != 0 && length < sizeof(text))
	{
		unsigned int width = 0;
		unsigned int height = 0;
		if (sscanf_s(text, "%ux%u", &width, &height) == 2 && width >= 320 && height >= 240)
		{
			m_fullscreen = kScreenMode_Windowed;
			m_width = width;
			m_height = height;
		}
	}
}

int PcGameSettings::Load()
{
	SetDefaults();
	wchar_t path[MAX_PATH];
	// not in the original: SART_SETTINGS names another settings file (automated runs, leaving the player's alone)
	const DWORD overrideLength = GetEnvironmentVariableW(L"SART_SETTINGS", path, MAX_PATH);
	const bool overridden = overrideLength != 0 && overrideLength < MAX_PATH;
	if (overridden || SHGetFolderPathW(0, CSIDL_PERSONAL, 0, 0, path) >= 0)
	{
		if (!overridden)
		{
			PathAppendW(path, L"\\SART\\settings.xml");
		}
		FILE* const file = _wfopen(path, L"rb");
		if (file != 0)
		{
			fseek(file, 0, SEEK_END);
			const size_t size = ftell(file);
			if (size != 0)
			{
				fseek(file, 0, SEEK_SET);
				if (g_pGlobalAllocator == 0)
				{
					g_pGlobalAllocator = GetGlobalAllocator();
				}
				unsigned char* const data = static_cast<unsigned char*>(g_pGlobalAllocator->Alloc(size, 4, 1, 0));
				fread(data, size, 1, file);
				SlXMLFileLoader loader(data, size);
				SlXMLAttribute* const config = loader.FindAttribute("config", 0);
				if (config != 0)
				{
					ReadXml(config);
				}
				if (g_pGlobalAllocator == 0)
				{
					g_pGlobalAllocator = GetGlobalAllocator();
				}
				g_pGlobalAllocator->Free(data, 1);
			}
			fclose(file);
		}
	}
	ApplyEnvironment();
	return 1;
}

namespace
{
	// An accessor with a function static.
	PcGameSettings& Settings()
	{
		static PcGameSettings s_settings;
		return s_settings;
	}
}

void PcGameSettings_ApplyToEngine(SlRendererInitParams& renderer, SlDisplayInitParams& display,
	SlAnimManagerInitParams& animation, SlResourceDatabaseInitParams& resources,
	SlEngineAllocatorParams& allocators, SlSceneManagerInitParams& scene)
{
	Settings().Load();
	switch (Settings().m_language)
	{
	case PcGameSettings::kLanguage_English:
		SumoPlatform::GetInstance()->m_language = SumoPlatformLanguage_English;
		break;
	case PcGameSettings::kLanguage_French:
		SumoPlatform::GetInstance()->m_language = SumoPlatformLanguage_French;
		break;
	case PcGameSettings::kLanguage_German:
		SumoPlatform::GetInstance()->m_language = SumoPlatformLanguage_German;
		break;
	case PcGameSettings::kLanguage_Italian:
		SumoPlatform::GetInstance()->m_language = SumoPlatformLanguage_Italian;
		break;
	case PcGameSettings::kLanguage_Spanish:
		SumoPlatform::GetInstance()->m_language = SumoPlatformLanguage_Spanish;
		break;
	}

	{
		// not in the original: a size left out is the desktop's current one in full screen, 1920x1080 in a window
		const bool window = Settings().m_fullscreen == PcGameSettings::kScreenMode_Windowed;
		const unsigned int defaultWidth = window ? PcGameSettings::kDefaultWindowWidth : GetSystemMetrics(SM_CXSCREEN);
		const unsigned int defaultHeight = window ? PcGameSettings::kDefaultWindowHeight : GetSystemMetrics(SM_CYSCREEN);
		SeApp::ms_pSingleton->m_settings.m_width = Settings().m_width != 0 ? Settings().m_width : defaultWidth;
		SeApp::ms_pSingleton->m_settings.m_height = Settings().m_height != 0 ? Settings().m_height : defaultHeight;
	}
	SeApp::ms_pSingleton->m_settings.m_displayColourBits = Settings().m_bpp;
	SeApp::ms_pSingleton->m_settings.m_displaySettingDC = Settings().m_vsync;
	{
		// not in the original: frames are not tied to the ticks, so the frames are built at the cap (or as fast as they
		// can be)
		const unsigned int cap = Settings().m_frameCap;
		g_SlDisplay_MinPresentTime = cap != 0 ? 1.0 / static_cast<double>(cap) : 0.0;
	}
	// not in the original (always 60 Hz, <screenmode><refresh> read but unused): the full screen refresh asked for, in
	// every mode (0, the default: the desktop's)
	g_SlDisplay_FullScreenRefresh = Settings().m_refresh;
	// not in the original: Direct3D 9 on Vulkan (DXVK) when asked for
	g_SlDisplay_Vulkan = Settings().m_vulkan;
	g_SlDisplay_VulkanResizableBar = Settings().m_resizableBar;
	g_SlDisplay_LowLatency = Settings().m_lowLatency < kSlLatency_Count ? Settings().m_lowLatency : static_cast<unsigned int>(kSlLatency_Game);
	SlLatency_Choose(g_SlDisplay_LowLatency);
	SlRayTracing_Choose(g_SlDisplay_Vulkan != 0 && (Settings().m_rayTracedShadows != 0 || Settings().m_rayTracedOcclusion != 0 || Settings().m_rayTracedReflections != 0 || Settings().m_rayTracedBounced != 0));
	SlUpscaler_Choose(g_SlDisplay_Vulkan != 0 ? Settings().m_upscaler : static_cast<unsigned int>(kSlUpscaler_Off));
	// not in the original: the physics rate, the multiplier's ticks to each 60 Hz update (SART_SIMRATE may override it
	// at the loop's first pass)
	{
		const unsigned int multiplier = Settings().m_physicsRate;
		const unsigned int most = SeTickRate::kMaxRate / SeTickRate::kBaseRate;
		SeTickRate::g_rate = SeTickRate::kBaseRate * (multiplier < 1 ? 1 : (multiplier > most ? most : multiplier));
	}
	// not in the original: the 1 ms system timer, for the frame cap's and the ticks' deadlines (the original's present
	// limiter waited in Sleep(1) steps of the 15.6 ms timer, overshooting every frame: about 55 fps, the game at 55/60)
	timeBeginPeriod(1);
	switch (Settings().m_fullscreen)
	{
	case PcGameSettings::kScreenMode_Windowed:
		SeApp::ms_pSingleton->m_settings.m_windowed = 1;
		SeApp::ms_pSingleton->m_settings.m_desktopFullScreen = 0;
		break;
	case PcGameSettings::kScreenMode_Desktop:
		SeApp::ms_pSingleton->m_settings.m_windowed = 1;
		SeApp::ms_pSingleton->m_settings.m_desktopFullScreen = 1;
		SeApp::ms_pSingleton->m_settings.m_width = GetSystemMetrics(SM_CXSCREEN);
		SeApp::ms_pSingleton->m_settings.m_height = GetSystemMetrics(SM_CYSCREEN);
		break;
	default:
		SeApp::ms_pSingleton->m_settings.m_windowed = 0;
		SeApp::ms_pSingleton->m_settings.m_desktopFullScreen = 0;
		break;
	}

	const PcGameSettings& device = Settings();
	SeApp::ms_pSingleton->m_deviceGuidWord0 = device.m_deviceGuidWords[0];
	SeApp::ms_pSingleton->m_deviceGuidWord1 = device.m_deviceGuidWords[1];
	SeApp::ms_pSingleton->m_deviceGuidWord2 = device.m_deviceGuidWords[2];
	SeApp::ms_pSingleton->m_deviceGuidWord3 = device.m_deviceGuidWords[3];
	SeApp::ms_pSingleton->m_settings.m_ambientOcclusion = Settings().m_ambientOcclusion != 0 ? 1 : 0;
	SeApp::ms_pSingleton->m_settings.m_antiAliasing = Settings().m_antialias != 0 ? 1 : 0;
	SlAntiAliasing::s_mode = Settings().m_antialias < kSlAntiAliasing_Count ? Settings().m_antialias : kSlAntiAliasing_SMAA;
	SlUpscaling::s_upscaler = Settings().m_upscaler;
	SlUpscaling::s_scale = Settings().m_renderScale;
	SeApp::ms_pSingleton->m_settings.m_splitScreen = Settings().m_modelLevel == 0;
	GameDataLoader::ms_bestModels = Settings().m_modelLevel >= 2;
	SlModel::s_fullDetail = Settings().m_modelLevel >= 3;
	SeApp::ms_pSingleton->m_settings.m_motionBlurEnabled = Settings().m_motionBlur;
	SeApp::ms_pSingleton->m_settings.m_motionBlur = Settings().m_motionBlur;
	// not in the original: the blur's length by level, 3 the original's
	static const float kMotionBlurLengths[] = { 0.0f, 1.0f / 3.0f, 2.0f / 3.0f, 1.0f, 1.5f };
	const unsigned int kMostMotionBlur = sizeof(kMotionBlurLengths) / sizeof(kMotionBlurLengths[0]) - 1;
	SlSceneTonalBloomColourGradingTask::s_motionBlurLength =
		kMotionBlurLengths[Settings().m_motionBlur < kMostMotionBlur ? Settings().m_motionBlur : kMostMotionBlur];
	SeApp::ms_pSingleton->m_settings.m_screenSplashes = Settings().m_screenSplash;
	SlSceneSSAOTask::s_quality = Settings().m_ambientOcclusion >= 2 ? static_cast<int>(Settings().m_ambientOcclusion) - 1 : 0;
	WaterReflections::s_level = Settings().m_reflections;
	SlScreenShine::s_enabled = Settings().m_reflections;
	// not in the original (which reads but does not use them): water and texture detail, and anisotropic filtering
	Water13Renderable_Platform::s_maxLodDrop = Settings().m_waterLevel >= 3 ? -1 : 2 - static_cast<int>(Settings().m_waterLevel);
	g_SlTexture_Platform_skipMips = Settings().m_textureLevel >= 2 ? 0u : 2u - Settings().m_textureLevel;
	// steps 0 to 4: off (as each material asks), then 2x, 4x, 8x and 16x
	cStartup::ms_skipIntro = Settings().m_skipIntro != 0;
	CameraManager::ms_splitScreen = Settings().m_splitScreen;
	g_SlMaterialRegistration_Platform_anisotropySetting = Settings().m_anisotropy == 0 ? 0u : 1u << (Settings().m_anisotropy < 4 ? Settings().m_anisotropy : 4u);
	static const float kShadowBlurs[] = { 0.0f, 0.06f, 0.12f, 0.24f, 0.48f };
	SlScenePSSMMaskTask::s_blur = kShadowBlurs[Settings().m_shadowBlur < 4 ? Settings().m_shadowBlur : 4];
	SlScenePSSMTask::s_quality = Settings().m_shadowQuality < SlScenePSSMTask::kMostQuality ? Settings().m_shadowQuality : SlScenePSSMTask::kMostQuality;
	switch (Settings().m_shadowLevel)
	{
	case 0:
		SeApp::ms_pSingleton->m_settings.m_shadowLevel = 0;
		break;
	case 1:
		SeApp::ms_pSingleton->m_settings.m_shadowLevel = 1;
		break;
	case 2:
		SeApp::ms_pSingleton->m_settings.m_shadowLevel = 2;
		break;
	default:
		// not in the original: 3 and up, level 2 with each step doubling the shadow texture (as far as the device and
		// its memory allow, SlScenePSSMTask_Platform::Init)
		SeApp::ms_pSingleton->m_settings.m_shadowLevel = Settings().m_shadowLevel > PcGameSettings::kMostShadowLevel ? static_cast<int>(PcGameSettings::kMostShadowLevel) : static_cast<int>(Settings().m_shadowLevel);
		break;
	}

	renderer.m_listenerCount = 0x20000;
	renderer.m_pRenderAllocator = &g_SeSceneGraphCacheHeapAllocator;
	renderer.m_pGpuAllocator = &g_SeSceneGraphCacheHeapAllocator;
	renderer.m_commandRingSize = 0x600000 * (sizeof(void*) / 4);  // (the commands hold pointers)
	renderer.m_scratchSize = 0x400000;
	renderer.m_stackSize = 0x200000;
	display.m_window = SeApp::ms_pSingleton->m_platform.GetWindow();
	display.m_presentInterval = 2;
	animation.m_pAllocator = &g_SeSceneGraphCacheHeapAllocator;
	animation.m_pCacheAllocator = &g_SeSceneGraphCacheHeapAllocator;
	resources.m_pCpuAllocator = &g_SeSceneGraphCacheHeapAllocator;
	resources.m_pGpuAllocator = &g_SeSceneGraphCacheHeapAllocator;
	resources.m_entryTableSize = 16384;
	resources.m_handlerTableSize = 384;
	allocators.m_pSceneAllocator = &g_SeSceneGraphCacheHeapAllocator;
	allocators.m_pTempAllocator = &g_SeSceneGraphCacheHeapAllocator;
	scene.m_maxEntities = 8192;
	scene.m_sortListSize = 4096;
	display.m_noIntZ = SeApp::ms_pSingleton->FindCommandLineArg("nointz") != 0;
	SeApp::ms_pSingleton->m_platform.m_escapeQuits = 0;
	SeApp::ms_pSingleton->m_platform.m_hIcon = LoadIconW(GetModuleHandleW(0), MAKEINTRESOURCEW(7));
	SeApp::ms_pSingleton->SetUidName("ASN", 1);
}

// Not in the original game: the <raytracing> settings, when the device can trace rays; else the ones in <graphics> stay. The
// shadow maps are still drawn, for what reads them itself (glass, particles), at the original's best: rays for the rest
// need no finer ones. The occlusion keeps the screen's own best to fall back on. (SART_VIEWS compares with <graphics>' own.)
void PcGameSettings_ApplyRayTracing()
{
	if (!SlRayTracing_IsAvailable())
	{
		return;
	}
	// (the environment may give any number)
	SlRayTracedLighting::s_shadows = min(Settings().m_rayTracedShadows, SlRayTracedLighting::kMostShadows + 0);
	SlRayTracedLighting::s_occlusion = min(Settings().m_rayTracedOcclusion, SlRayTracedLighting::kMostOcclusion + 0);
	SlRayTracedLighting::s_reflections = min(Settings().m_rayTracedReflections, SlRayTracedLighting::kMostReflections + 0);
	SlRayTracedLighting::s_bounced = min(Settings().m_rayTracedBounced, SlRayTracedLighting::kMostBounced + 0);
	if (SlRayTracedLighting::s_shadows != 0 && getenv("SART_VIEWS") == 0 && getenv("SART_PATH") == 0)
	{
		SeApp::ms_pSingleton->m_settings.m_shadowLevel = 2;
		SlScenePSSMTask::s_quality = 2;
	}
	if (SlRayTracedLighting::s_occlusion != 0)
	{
		SeApp::ms_pSingleton->m_settings.m_ambientOcclusion = 1;
		SlSceneSSAOTask::s_quality = 2;
	}
	if (SlRayTracedLighting::s_reflections != 0)
	{
		WaterReflections::s_level = 1;
	}
}
