// Not in the original game: AMD's FSR 3.1 (FidelityFX SDK), as one of the upscalers (see SlUpscaler.h).

#ifdef _WIN64

#include "SlUpscalerLibrary.h"

#include <ffx_api/ffx_upscale.h>
#include <ffx_api/vk/ffx_api_vk.h>

namespace
{
	struct Functions
	{
		PfnFfxCreateContext m_pCreate;
		PfnFfxDestroyContext m_pDestroy;
		PfnFfxDispatch m_pDispatch;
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
			const HMODULE module = SlUpscaler_Load(L"amd_fidelityfx_vk.dll");
			if (module != 0)
			{
				g_functions.m_pCreate = reinterpret_cast<PfnFfxCreateContext>(GetProcAddress(module, "ffxCreateContext"));
				g_functions.m_pDestroy = reinterpret_cast<PfnFfxDestroyContext>(GetProcAddress(module, "ffxDestroyContext"));
				g_functions.m_pDispatch = reinterpret_cast<PfnFfxDispatch>(GetProcAddress(module, "ffxDispatch"));
			}
		}

		const char* GetName() const override
		{
			return "FSR";
		}

		bool IsLoaded() const override
		{
			return g_functions.m_pCreate != 0 && g_functions.m_pDestroy != 0 && g_functions.m_pDispatch != 0;
		}

		SlUpscalerContext* Create(dxvk::DxvkDevice& device, const SlUpscalerFrame& frame) override
		{
			ffxCreateBackendVKDesc backend = {};
			backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
			backend.vkDevice = device.handle();
			backend.vkPhysicalDevice = device.adapter()->handle();
			backend.vkDeviceProcAddr = GetFunction;
			g_pGetDeviceProcAddr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(device.adapter()->vki()->sym("vkGetDeviceProcAddr"));
			ffxCreateContextDescUpscale upscale = {};
			upscale.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
			upscale.header.pNext = &backend.header;
			upscale.flags = FFX_UPSCALE_ENABLE_HIGH_DYNAMIC_RANGE | FFX_UPSCALE_ENABLE_AUTO_EXPOSURE;
			if (SlUpscaler_GetDebugging() != 0)
			{
				upscale.flags |= FFX_UPSCALE_ENABLE_DEBUG_CHECKING;
				upscale.fpMessage = OnMessage;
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
			FsrContext* const context = new FsrContext;
			context->m_context = created;
			return context;
		}
	};
}

SlUpscalerLibrary& SlFsr_GetLibrary()
{
	static FsrLibrary s_library;
	return s_library;
}

#endif
