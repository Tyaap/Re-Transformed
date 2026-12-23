// Not in the original game: AMD's FSR (FidelityFX SDK), as one of the upscalers (see SlUpscaler.h). The library picks the
// newest version the graphics card and its driver can run: FSR 4 on AMD's cards that have what it needs, else FSR 3.1.

#ifdef _WIN64

#include "SlUpscalerLibrary.h"

#include <upscalers/include/ffx_upscale.h>
#include <api/include/vk/ffx_api_vk.h>

namespace
{
	struct Functions
	{
		PfnFfxCreateContext m_pCreate;
		PfnFfxDestroyContext m_pDestroy;
		PfnFfxDispatch m_pDispatch;
		PfnFfxQuery m_pQuery;
	};
	Functions g_functions = { };

	void OnMessage(uint32_t type, const wchar_t* message)
	{
		dxvk::Logger::warn(dxvk::str::format("SlFsr: ", type == FFX_API_MESSAGE_TYPE_ERROR ? "error: " : "", dxvk::str::fromws(message)));
	}

	// The device's functions, for the library: it calls those of debug labels without checking that they are there, and
	// asks for one by the name it had as an extension, which DXVK's device (Vulkan 1.3) doesn't turn on
	PFN_vkGetDeviceProcAddr g_pGetDeviceProcAddr = 0;

	VKAPI_ATTR void VKAPI_CALL BeginNoLabel(VkCommandBuffer, const VkDebugUtilsLabelEXT*)
	{
	}

	VKAPI_ATTR void VKAPI_CALL EndNoLabel(VkCommandBuffer)
	{
	}

	VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL GetFunction(VkDevice device, const char* name)
	{
		const PFN_vkVoidFunction function = g_pGetDeviceProcAddr(device, name);
		if (function != 0)
		{
			return function;
		}
		if (strcmp(name, "vkCmdBeginDebugUtilsLabelEXT") == 0)
		{
			return reinterpret_cast<PFN_vkVoidFunction>(BeginNoLabel);
		}
		if (strcmp(name, "vkCmdEndDebugUtilsLabelEXT") == 0)
		{
			return reinterpret_cast<PFN_vkVoidFunction>(EndNoLabel);
		}
		if (strcmp(name, "vkGetBufferMemoryRequirements2KHR") == 0)
		{
			return g_pGetDeviceProcAddr(device, "vkGetBufferMemoryRequirements2");
		}
		return 0;
	}

	FfxApiResource GetResource(VkImage image, uint32_t format, uint32_t width, uint32_t height, bool written)
	{
		FfxApiResource resource = {};
		resource.resource = image;
		resource.description.type = FFX_API_RESOURCE_TYPE_TEXTURE2D;
		resource.description.format = format;
		resource.description.width = width;
		resource.description.height = height;
		resource.description.depth = 1;
		resource.description.mipCount = 1;
		resource.description.usage = written ? FFX_API_RESOURCE_USAGE_UAV : FFX_API_RESOURCE_USAGE_READ_ONLY;
		resource.state = written ? FFX_API_RESOURCE_STATE_UNORDERED_ACCESS : FFX_API_RESOURCE_STATE_COMPUTE_READ;
		return resource;
	}

	// SART_FSRVERSION: a version's name or the start of it ("3", "4.1"), to have that one instead of the newest; 0 without it
	uint64_t GetWantedVersion(VkDeviceContext& device)
	{
		uint64_t ids[16];
		const char* names[16];
		uint64_t count = 16;
		ffxQueryDescGetVersions query = {};
		query.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
		query.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
		query.device = &device;
		query.outputCount = &count;
		query.versionIds = ids;
		query.versionNames = names;
		const ffxReturnCode_t result = g_functions.m_pQuery(0, &query.header);
		if (result != FFX_API_RETURN_OK)
		{
			dxvk::Logger::warn(dxvk::str::format("SlFsr: no list of versions (", result, ")"));
			return 0;
		}
		const char* const wanted = getenv("SART_FSRVERSION");
		uint64_t found = 0;
		std::string list;
		for (uint64_t i = 0; i < count && i < 16; ++i)
		{
			list += std::string(" ") + names[i];
			if (found == 0 && wanted != 0 && strncmp(names[i], wanted, strlen(wanted)) == 0)
			{
				found = ids[i];
			}
		}
		dxvk::Logger::info("SlFsr: versions for this graphics card:" + list);
		return found;
	}

	// a structure of a Vulkan pNext chain, or 0
	void* Find(void* chain, VkStructureType type)
	{
		VkBaseOutStructure* it = static_cast<VkBaseOutStructure*>(chain);
		while (it != 0 && it->sType != type)
		{
			it = it->pNext;
		}
		return it;
	}

	struct FsrContext : public SlUpscalerContext
	{
		ffxContext m_context = 0;

		~FsrContext()
		{
			const std::lock_guard<std::mutex> lock(SlUpscaler_GetMutex());
			g_functions.m_pDestroy(&m_context, 0);
		}

		bool Record(VkCommandBuffer commands, const SlUpscalerFrame& frame, const SlUpscalerImages& images) override
		{
			ffxDispatchDescUpscale upscale = {};
			upscale.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
			upscale.commandList = commands;
			upscale.color = GetResource(images.m_images[SlUpscalerImages::kColour].m_image, FFX_API_SURFACE_FORMAT_R16G16B16A16_FLOAT, frame.m_width, frame.m_height, false);
			upscale.depth = GetResource(images.m_images[SlUpscalerImages::kDepth].m_image, FFX_API_SURFACE_FORMAT_R32_FLOAT, frame.m_width, frame.m_height, false);
			upscale.motionVectors = GetResource(images.m_images[SlUpscalerImages::kMotion].m_image, FFX_API_SURFACE_FORMAT_R16G16B16A16_FLOAT, frame.m_width, frame.m_height, false);
			upscale.reactive = GetResource(images.m_images[SlUpscalerImages::kReactive].m_image, FFX_API_SURFACE_FORMAT_R16_FLOAT, frame.m_width, frame.m_height, false);
			upscale.output = GetResource(images.m_images[SlUpscalerImages::kOutput].m_image, FFX_API_SURFACE_FORMAT_R16G16B16A16_FLOAT, frame.m_outputWidth, frame.m_outputHeight, true);
			upscale.jitterOffset.x = frame.m_jitterX;
			upscale.jitterOffset.y = frame.m_jitterY;
			upscale.motionVectorScale.x = static_cast<float>(frame.m_width);
			upscale.motionVectorScale.y = static_cast<float>(frame.m_height);
			upscale.renderSize.width = frame.m_width;
			upscale.renderSize.height = frame.m_height;
			upscale.upscaleSize.width = frame.m_outputWidth;
			upscale.upscaleSize.height = frame.m_outputHeight;
			upscale.frameTimeDelta = frame.m_milliseconds;
			upscale.preExposure = 1.0f;
			upscale.reset = frame.m_reset;
			upscale.cameraNear = frame.m_near;
			upscale.cameraFar = frame.m_far;
			upscale.cameraFovAngleVertical = frame.m_fovY;
			upscale.viewSpaceToMetersFactor = 1.0f;
			upscale.flags = SlUpscaler_GetDebugging() >= 2 ? FFX_UPSCALE_FLAG_DRAW_DEBUG_VIEW : 0;
			const ffxReturnCode_t result = g_functions.m_pDispatch(&m_context, &upscale.header);
			if (result != FFX_API_RETURN_OK)
			{
				dxvk::Logger::err(dxvk::str::format("SlFsr: ffxDispatch failed (", result, ")"));
				return false;
			}
			return true;
		}
	};

	class FsrLibrary : public SlUpscalerLibrary
	{
	public:
		FsrLibrary()
		{
			// (the loader finds the upscaler by itself, but without it only says so when a context is made)
			const HMODULE module = SlUpscaler_Load(L"amd_fidelityfx_upscaler_vk.dll") != 0 ? SlUpscaler_Load(L"amd_fidelityfx_loader_vk.dll") : 0;
			if (module != 0)
			{
				g_functions.m_pCreate = reinterpret_cast<PfnFfxCreateContext>(GetProcAddress(module, "ffxCreateContext"));
				g_functions.m_pDestroy = reinterpret_cast<PfnFfxDestroyContext>(GetProcAddress(module, "ffxDestroyContext"));
				g_functions.m_pDispatch = reinterpret_cast<PfnFfxDispatch>(GetProcAddress(module, "ffxDispatch"));
				g_functions.m_pQuery = reinterpret_cast<PfnFfxQuery>(GetProcAddress(module, "ffxQuery"));
			}
		}

		const char* GetName() const override
		{
			return "FSR";
		}

		bool IsLoaded() const override
		{
			return g_functions.m_pCreate != 0 && g_functions.m_pDestroy != 0 && g_functions.m_pDispatch != 0 && g_functions.m_pQuery != 0;
		}

		// FSR 4 needs more of the device than DXVK turns on. Only what the card has is asked for, as FSR 3.1 does without
		bool AddDeviceExtensions(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, uint32_t vendor, std::vector<std::string>& names) override
		{
			m_cooperativeMatrix = false;
			m_float8 = false;
			m_isAmd = vendor == uint32_t(dxvk::DxvkGpuVendor::Amd);
			if (!m_isAmd)
			{
				return true;
			}
			uint32_t count = 0;
			vk.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
			std::vector<VkExtensionProperties> properties(count);
			vk.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, properties.data());
			for (const VkExtensionProperties& extension : properties)
			{
				m_cooperativeMatrix |= strcmp(extension.extensionName, VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME) == 0;
				m_float8 |= strcmp(extension.extensionName, VK_EXT_SHADER_FLOAT8_EXTENSION_NAME) == 0;
			}
			if (m_cooperativeMatrix)
			{
				names.push_back(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME);
			}
			if (m_float8)
			{
				names.push_back(VK_EXT_SHADER_FLOAT8_EXTENSION_NAME);
			}
			return true;
		}

		bool AddDeviceFeatures(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, void*& chain) override
		{
			if (!m_isAmd)
			{
				return true;
			}
			// what the card has
			m_matrixFeatures = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR };
			m_float8Features = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT };
			VkPhysicalDeviceVulkan13Features has13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
			VkPhysicalDeviceVulkan12Features has12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &has13 };
			VkPhysicalDeviceFeatures2 has = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &has12 };
			if (m_cooperativeMatrix)
			{
				m_matrixFeatures.pNext = has.pNext;
				has.pNext = &m_matrixFeatures;
			}
			if (m_float8)
			{
				m_float8Features.pNext = has.pNext;
				has.pNext = &m_float8Features;
			}
			vk.vkGetPhysicalDeviceFeatures2(physical, &has);
			// turned on in DXVK's structures, and the two that DXVK doesn't have put before them
			VkPhysicalDeviceFeatures2* const features = static_cast<VkPhysicalDeviceFeatures2*>(Find(chain, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2));
			VkPhysicalDeviceVulkan12Features* const features12 = static_cast<VkPhysicalDeviceVulkan12Features*>(Find(chain, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES));
			VkPhysicalDeviceVulkan13Features* const features13 = static_cast<VkPhysicalDeviceVulkan13Features*>(Find(chain, VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES));
			if (features == 0 || features12 == 0 || features13 == 0)
			{
				return false;
			}
			features->features.shaderStorageImageReadWithoutFormat |= has.features.shaderStorageImageReadWithoutFormat;
			features->features.shaderStorageImageWriteWithoutFormat |= has.features.shaderStorageImageWriteWithoutFormat;
			features12->shaderFloat16 |= has12.shaderFloat16;
			features12->shaderInt8 |= has12.shaderInt8;
			features12->storageBuffer8BitAccess |= has12.storageBuffer8BitAccess;
			features12->shaderStorageBufferArrayNonUniformIndexing |= has12.shaderStorageBufferArrayNonUniformIndexing;
			features12->vulkanMemoryModelDeviceScope |= has12.vulkanMemoryModelDeviceScope;
			features13->shaderIntegerDotProduct |= has13.shaderIntegerDotProduct;
			if (m_cooperativeMatrix)
			{
				m_matrixFeatures.cooperativeMatrixRobustBufferAccess = VK_FALSE;
				m_matrixFeatures.pNext = chain;
				chain = &m_matrixFeatures;
			}
			if (m_float8)
			{
				m_float8Features.pNext = chain;
				chain = &m_float8Features;
			}
			return true;
		}

		SlUpscalerContext* Create(dxvk::DxvkDevice& device, const SlUpscalerFrame& frame) override
		{
			ffxCreateBackendVKDesc backend = {};
			backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
			backend.deviceContext.vkDevice = device.handle();
			backend.deviceContext.vkPhysicalDevice = device.adapter()->handle();
			backend.deviceContext.vkDeviceProcAddr = GetFunction;
			g_pGetDeviceProcAddr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(device.adapter()->vki()->sym("vkGetDeviceProcAddr"));
			ffxCreateContextDescUpscaleVersion version = {};
			version.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE_VERSION;
			version.header.pNext = &backend.header;
			version.version = FFX_UPSCALER_VERSION;
			ffxOverrideVersion wanted = {};
			wanted.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
			wanted.versionId = GetWantedVersion(backend.deviceContext);
			if (wanted.versionId != 0)
			{
				backend.header.pNext = &wanted.header;
			}
			ffxCreateContextDescUpscale upscale = {};
			upscale.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
			upscale.header.pNext = &version.header;
			upscale.flags = FFX_UPSCALE_ENABLE_HIGH_DYNAMIC_RANGE | FFX_UPSCALE_ENABLE_AUTO_EXPOSURE;
			if (SlUpscaler_GetDebugging() != 0)
			{
				upscale.flags |= FFX_UPSCALE_ENABLE_DEBUG_CHECKING;
				upscale.fpMessage = OnMessage;
			}
			if (SlUpscaler_GetDebugging() >= 2)
			{
				upscale.flags |= FFX_UPSCALE_ENABLE_DEBUG_VISUALIZATION;
			}
			upscale.maxRenderSize.width = frame.m_width;
			upscale.maxRenderSize.height = frame.m_height;
			upscale.maxUpscaleSize.width = frame.m_outputWidth;
			upscale.maxUpscaleSize.height = frame.m_outputHeight;
			ffxContext created = 0;
			const ffxReturnCode_t result = g_functions.m_pCreate(&created, &upscale.header, 0);
			if (result != FFX_API_RETURN_OK)
			{
				dxvk::Logger::err(dxvk::str::format("SlFsr: ffxCreateContext failed (", result, ")"));
				return 0;
			}
			ffxQueryGetProviderVersion used = {};
			used.header.type = FFX_API_QUERY_DESC_TYPE_GET_PROVIDER_VERSION;
			if (g_functions.m_pQuery(&created, &used.header) == FFX_API_RETURN_OK && used.versionName != 0)
			{
				dxvk::Logger::info(dxvk::str::format("SlFsr: FSR ", used.versionName));
			}
			FsrContext* const context = new FsrContext;
			context->m_context = created;
			return context;
		}

	private:
		bool m_isAmd = false;
		bool m_cooperativeMatrix = false;  // the card has the extensions
		bool m_float8 = false;
		VkPhysicalDeviceCooperativeMatrixFeaturesKHR m_matrixFeatures = { };  // in the chain the device is made with
		VkPhysicalDeviceShaderFloat8FeaturesEXT m_float8Features = { };
	};
}

SlUpscalerLibrary& SlFsr_GetLibrary()
{
	static FsrLibrary s_library;
	return s_library;
}

#endif
