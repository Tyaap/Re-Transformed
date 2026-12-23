// Not in the original game: NVIDIA's DLSS, as one of the upscalers (see SlUpscaler.h). Only GeForce RTX cards run it.
// DLSS itself is NVIDIA's nvngx_dlss.dll beside the exe, which NGX, the part of NVIDIA's driver this asks, loads. Without it
// NGX finds no DLSS for this game, even where the driver has downloaded some (NVSDK_NGX_Result_FAIL_NotImplemented). NGX may
// use a newer one of the driver's in its place, and the presets are left to it, so what is chosen for the game in NVIDIA's
// app counts.

#ifdef _WIN64

#include "SlUpscalerLibrary.h"

#include <shlobj.h>

#include <nvsdk_ngx_vk.h>
#include <nvsdk_ngx_helpers.h>
#include <nvsdk_ngx_helpers_vk.h>

namespace
{
	// this game's own, made up for it, as NVIDIA asks of programs that it has given no number
	const char* const kProjectId = "6f0b8f0e-52c3-4c0b-9a5e-7d1c3e84b2f6";
	const char* const kEngineVersion = "1.0";

	wchar_t g_dataPath[MAX_PATH];  // where NGX may write
	wchar_t g_folder[MAX_PATH];    // the exe's
	const wchar_t* g_pFolders[1] = { g_folder };
	NVSDK_NGX_FeatureCommonInfo g_common = {};
	unsigned int g_contexts = 0;   // NGX runs while there are any

	bool Check(NVSDK_NGX_Result result, const char* what)
	{
		if (NVSDK_NGX_FAILED(result))
		{
			dxvk::Logger::warn(dxvk::str::format("SlDlss: ", what, ": ", dxvk::str::fromws(GetNGXResultAsString(result))));
			return false;
		}
		return true;
	}

	void NVSDK_CONV OnMessage(const char* message, NVSDK_NGX_Logging_Level, NVSDK_NGX_Feature)
	{
		std::string text = std::string("SlDlss: ") + message;
		while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
		{
			text.pop_back();
		}
		dxvk::Logger::info(text);
	}

	NVSDK_NGX_Application_Identifier GetIdentifier()
	{
		NVSDK_NGX_Application_Identifier identifier = {};
		identifier.IdentifierType = NVSDK_NGX_Application_Identifier_Type_Project_Id;
		identifier.v.ProjectDesc.ProjectId = kProjectId;
		identifier.v.ProjectDesc.EngineType = NVSDK_NGX_ENGINE_TYPE_CUSTOM;
		identifier.v.ProjectDesc.EngineVersion = kEngineVersion;
		return identifier;
	}

	NVSDK_NGX_FeatureDiscoveryInfo GetDiscovery()
	{
		NVSDK_NGX_FeatureDiscoveryInfo info = {};
		info.SDKVersion = NVSDK_NGX_Version_API;
		info.FeatureID = NVSDK_NGX_Feature_SuperSampling;
		info.Identifier = GetIdentifier();
		info.ApplicationDataPath = g_dataPath;
		info.FeatureInfo = &g_common;
		return info;
	}

	// The driver looks for a newer DLSS and downloads it. That can take long, so it has a thread; what it brings is used
	// the next time the game starts
	DWORD WINAPI Update(void*)
	{
		const NVSDK_NGX_Application_Identifier identifier = GetIdentifier();
		if (Check(NVSDK_NGX_UpdateFeature(&identifier, NVSDK_NGX_Feature_SuperSampling), "NVSDK_NGX_UpdateFeature"))
		{
			dxvk::Logger::info("SlDlss: the driver has looked for a newer DLSS");
		}
		return 0;
	}

	// The mode made for the size nearest to the picture's among those that take it, and that size
	void FindMode(NVSDK_NGX_Parameter* parameters, const SlUpscalerFrame& frame, NVSDK_NGX_DLSS_Create_Params& create)
	{
		static const NVSDK_NGX_PerfQuality_Value s_modes[] = { NVSDK_NGX_PerfQuality_Value_MaxQuality, NVSDK_NGX_PerfQuality_Value_Balanced,
			NVSDK_NGX_PerfQuality_Value_MaxPerf, NVSDK_NGX_PerfQuality_Value_UltraPerformance };
		create.Feature.InWidth = frame.m_width;
		create.Feature.InHeight = frame.m_height;
		create.Feature.InTargetWidth = frame.m_outputWidth;
		create.Feature.InTargetHeight = frame.m_outputHeight;
		if (frame.m_width == frame.m_outputWidth && frame.m_height == frame.m_outputHeight)
		{
			create.Feature.InPerfQualityValue = NVSDK_NGX_PerfQuality_Value_DLAA;
			return;
		}
		const float scale = static_cast<float>(frame.m_width) / static_cast<float>(frame.m_outputWidth);
		create.Feature.InPerfQualityValue = scale > 0.62f ? NVSDK_NGX_PerfQuality_Value_MaxQuality : scale > 0.54f ? NVSDK_NGX_PerfQuality_Value_Balanced :
			scale > 0.42f ? NVSDK_NGX_PerfQuality_Value_MaxPerf : NVSDK_NGX_PerfQuality_Value_UltraPerformance;
		unsigned int nearest = ~0u;
		for (NVSDK_NGX_PerfQuality_Value mode : s_modes)
		{
			unsigned int width = 0;
			unsigned int height = 0;
			unsigned int mostWidth = 0;
			unsigned int mostHeight = 0;
			unsigned int leastWidth = 0;
			unsigned int leastHeight = 0;
			float sharpness = 0.0f;
			if (NVSDK_NGX_FAILED(NGX_DLSS_GET_OPTIMAL_SETTINGS(parameters, frame.m_outputWidth, frame.m_outputHeight, mode, &width, &height,
				&mostWidth, &mostHeight, &leastWidth, &leastHeight, &sharpness)) || width == 0 || height == 0 ||
				frame.m_width < leastWidth || frame.m_width > mostWidth || frame.m_height < leastHeight || frame.m_height > mostHeight)
			{
				continue;
			}
			const unsigned int distance = width > frame.m_width ? width - frame.m_width : frame.m_width - width;
			if (distance < nearest)
			{
				nearest = distance;
				create.Feature.InWidth = width;
				create.Feature.InHeight = height;
				create.Feature.InPerfQualityValue = mode;
			}
		}
	}

	NVSDK_NGX_Resource_VK GetResource(const SlUpscalerImage& image, unsigned int width, unsigned int height, bool written)
	{
		const VkImageSubresourceRange range = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		return NVSDK_NGX_Create_ImageView_Resource_VK(image.m_view, image.m_image, range, image.m_format, width, height, written);
	}

	struct DlssContext : public SlUpscalerContext
	{
		VkInstance m_instance = 0;
		VkPhysicalDevice m_physical = 0;
		VkDevice m_device = 0;
		PFN_vkGetInstanceProcAddr m_pGetInstanceProcAddr = 0;
		PFN_vkGetDeviceProcAddr m_pGetDeviceProcAddr = 0;
		bool m_counted = false;  // in g_contexts
		NVSDK_NGX_Parameter* m_pParameters = 0;
		NVSDK_NGX_Handle* m_pHandle = 0;

		~DlssContext()
		{
			const std::lock_guard<std::mutex> lock(SlUpscaler_GetMutex());
			if (m_pHandle != 0)
			{
				NVSDK_NGX_VULKAN_ReleaseFeature(m_pHandle);
			}
			if (m_pParameters != 0)
			{
				NVSDK_NGX_VULKAN_DestroyParameters(m_pParameters);
			}
			if (m_counted && --g_contexts == 0)
			{
				NVSDK_NGX_VULKAN_Shutdown1(m_device);
			}
		}

		// with the first frame's commands, which it adds to
		bool Start(VkCommandBuffer commands, const SlUpscalerFrame& frame)
		{
			if (g_contexts == 0 && !Check(NVSDK_NGX_VULKAN_Init_with_ProjectID(kProjectId, NVSDK_NGX_ENGINE_TYPE_CUSTOM, kEngineVersion, g_dataPath,
				m_instance, m_physical, m_device, m_pGetInstanceProcAddr, m_pGetDeviceProcAddr, &g_common), "NVSDK_NGX_VULKAN_Init_with_ProjectID"))
			{
				return false;
			}
			++g_contexts;
			m_counted = true;
			if (!Check(NVSDK_NGX_VULKAN_GetCapabilityParameters(&m_pParameters), "NVSDK_NGX_VULKAN_GetCapabilityParameters"))
			{
				m_pParameters = 0;
				return false;
			}
			int available = 0;
			if (NVSDK_NGX_FAILED(m_pParameters->Get(NVSDK_NGX_Parameter_SuperSampling_Available, &available)) || available == 0)
			{
				int why = static_cast<int>(NVSDK_NGX_Result_Fail);
				m_pParameters->Get(NVSDK_NGX_Parameter_SuperSampling_FeatureInitResult, &why);
				Check(static_cast<NVSDK_NGX_Result>(why), "the driver has no DLSS it can use");
				return false;
			}
			NVSDK_NGX_DLSS_Create_Params create = {};
			FindMode(m_pParameters, frame, create);
			create.InFeatureCreateFlags = NVSDK_NGX_DLSS_Feature_Flags_IsHDR | NVSDK_NGX_DLSS_Feature_Flags_MVLowRes | NVSDK_NGX_DLSS_Feature_Flags_AutoExposure;
			if (!Check(NGX_VULKAN_CREATE_DLSS_EXT1(m_device, commands, 1, 1, &m_pHandle, m_pParameters, &create), "NGX_VULKAN_CREATE_DLSS_EXT1"))
			{
				m_pHandle = 0;
				return false;
			}
			return true;
		}

		// (the reactive mask is not given: NVIDIA's guide says not to with its current models)
		bool Record(VkCommandBuffer commands, const SlUpscalerFrame& frame, const SlUpscalerImages& images) override
		{
			if (m_failed || (m_pHandle == 0 && !Start(commands, frame)))
			{
				return false;
			}
			NVSDK_NGX_Resource_VK colour = GetResource(images.m_images[SlUpscalerImages::kColour], frame.m_width, frame.m_height, false);
			NVSDK_NGX_Resource_VK depth = GetResource(images.m_images[SlUpscalerImages::kDepth], frame.m_width, frame.m_height, false);
			NVSDK_NGX_Resource_VK motion = GetResource(images.m_images[SlUpscalerImages::kMotion], frame.m_width, frame.m_height, false);
			NVSDK_NGX_Resource_VK output = GetResource(images.m_images[SlUpscalerImages::kOutput], frame.m_outputWidth, frame.m_outputHeight, true);
			NVSDK_NGX_VK_DLSS_Eval_Params evaluate = {};
			evaluate.Feature.pInColor = &colour;
			evaluate.Feature.pInOutput = &output;
			evaluate.pInDepth = &depth;
			evaluate.pInMotionVectors = &motion;
			evaluate.InJitterOffsetX = frame.m_jitterX;
			evaluate.InJitterOffsetY = frame.m_jitterY;
			evaluate.InRenderSubrectDimensions.Width = frame.m_width;
			evaluate.InRenderSubrectDimensions.Height = frame.m_height;
			evaluate.InReset = frame.m_reset ? 1 : 0;
			evaluate.InMVScaleX = static_cast<float>(frame.m_width);
			evaluate.InMVScaleY = static_cast<float>(frame.m_height);
			evaluate.InFrameTimeDeltaInMsec = frame.m_milliseconds;
			return Check(NGX_VULKAN_EVALUATE_DLSS_EXT(commands, m_pHandle, m_pParameters, &evaluate), "NGX_VULKAN_EVALUATE_DLSS_EXT");
		}
	};

	class DlssLibrary : public SlUpscalerLibrary
	{
	public:
		DlssLibrary()
		{
			// (as DXVK's log: SlDxvk.cpp)
			if (SHGetFolderPathW(0, CSIDL_PERSONAL, 0, 0, g_dataPath) < 0 || wcslen(g_dataPath) + 6 > MAX_PATH)
			{
				wcscpy_s(g_dataPath, L".");
			}
			else
			{
				wcscat_s(g_dataPath, L"\\SART");
				CreateDirectoryW(g_dataPath, 0);
			}
			const DWORD length = GetModuleFileNameW(0, g_folder, MAX_PATH);
			wchar_t* const name = length != 0 && length < MAX_PATH ? wcsrchr(g_folder, L'\\') : 0;
			if (name != 0)
			{
				*name = 0;
				g_common.PathListInfo.Path = g_pFolders;
				g_common.PathListInfo.Length = 1;
			}
			g_common.LoggingInfo.LoggingCallback = OnMessage;
			g_common.LoggingInfo.MinimumLoggingLevel = SlUpscaler_GetDebugging() != 0 ? NVSDK_NGX_LOGGING_LEVEL_VERBOSE : NVSDK_NGX_LOGGING_LEVEL_OFF;
			g_common.LoggingInfo.DisableOtherLoggingSinks = true;  // (no log files of its own)
		}

		const char* GetName() const override
		{
			return "DLSS";
		}

		bool IsLoaded() const override
		{
			return true;
		}

		bool AddInstanceExtensions(std::vector<std::string>& names) override
		{
			const NVSDK_NGX_FeatureDiscoveryInfo info = GetDiscovery();
			uint32_t count = 0;
			VkExtensionProperties* extensions = 0;
			if (!Check(NVSDK_NGX_VULKAN_GetFeatureInstanceExtensionRequirements(&info, &count, &extensions), "NVSDK_NGX_VULKAN_GetFeatureInstanceExtensionRequirements"))
			{
				return false;
			}
			Add(count, extensions, names);
			return true;
		}

		bool AddDeviceExtensions(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, uint32_t vendor, std::vector<std::string>& names) override
		{
			const NVSDK_NGX_FeatureDiscoveryInfo info = GetDiscovery();
			// (asked for before the support, which may depend on what it brings)
			static bool s_updating = false;
			if (vendor != 0x10DE)
			{
				dxvk::Logger::warn("SlDlss: not an NVIDIA graphics card");
				return false;
			}
			if (!s_updating)
			{
				s_updating = true;
				const HANDLE thread = CreateThread(0, 0, Update, 0, 0, 0);
				if (thread != 0)
				{
					CloseHandle(thread);
				}
			}
			NVSDK_NGX_FeatureRequirement requirement = {};
			const NVSDK_NGX_Result required = NVSDK_NGX_VULKAN_GetFeatureRequirements(vk.instance(), physical, &info, &requirement);
			if (!Check(required, "NVSDK_NGX_VULKAN_GetFeatureRequirements"))
			{
				if (required == NVSDK_NGX_Result_FAIL_NotImplemented)
				{
					dxvk::Logger::warn("SlDlss: is nvngx_dlss.dll beside the exe?");
				}
				return false;
			}
			if (requirement.FeatureSupported != NVSDK_NGX_FeatureSupportResult_Supported)
			{
				dxvk::Logger::warn(dxvk::str::format("SlDlss: not supported here (", static_cast<int>(requirement.FeatureSupported), ")"));
				return false;
			}
			uint32_t count = 0;
			VkExtensionProperties* extensions = 0;
			if (!Check(NVSDK_NGX_VULKAN_GetFeatureDeviceExtensionRequirements(vk.instance(), physical, &info, &count, &extensions), "NVSDK_NGX_VULKAN_GetFeatureDeviceExtensionRequirements"))
			{
				return false;
			}
			Add(count, extensions, names);
			return true;
		}

		SlUpscalerContext* Create(dxvk::DxvkDevice& device, const SlUpscalerFrame&) override
		{
			DlssContext* const context = new DlssContext;
			const dxvk::Rc<dxvk::vk::InstanceFn> vk = device.adapter()->vki();
			context->m_instance = vk->instance();
			context->m_physical = device.adapter()->handle();
			context->m_device = device.handle();
			context->m_pGetInstanceProcAddr = vk->getLoaderProc();
			context->m_pGetDeviceProcAddr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(vk->sym("vkGetDeviceProcAddr"));
			return context;
		}

	private:
		static void Add(uint32_t count, const VkExtensionProperties* extensions, std::vector<std::string>& names)
		{
			for (uint32_t i = 0; i < count; ++i)
			{
				// (part of Vulkan 1.2, where DXVK turns it on, and Vulkan does not allow both)
				if (strcmp(extensions[i].extensionName, "VK_EXT_buffer_device_address") != 0)
				{
					names.push_back(extensions[i].extensionName);
				}
			}
		}
	};
}

SlUpscalerLibrary& SlDlss_GetLibrary()
{
	static DlssLibrary s_library;
	return s_library;
}

#endif
