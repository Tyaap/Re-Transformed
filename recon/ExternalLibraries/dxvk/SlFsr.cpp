// Not in the original game: FSR 3.1 in DXVK's command buffers (see SlFsr.h).

#ifdef _WIN64

#include "d3d9_device.h"
#include "d3d9_texture.h"

#include <ffx_api/ffx_upscale.h>
#include <ffx_api/vk/ffx_api_vk.h>

#include "SlFsr.h"

namespace
{
	struct Library
	{
		PfnFfxCreateContext m_pCreate;
		PfnFfxDestroyContext m_pDestroy;
		PfnFfxDispatch m_pDispatch;
		bool m_loaded;

		Library() : m_pCreate(0), m_pDestroy(0), m_pDispatch(0), m_loaded(false)
		{
			// only the one beside the exe
			wchar_t path[MAX_PATH];
			const DWORD length = GetModuleFileNameW(0, path, MAX_PATH);
			wchar_t* const name = length != 0 && length < MAX_PATH ? wcsrchr(path, L'\\') : 0;
			if (name == 0 || name + 1 - path + 32 > MAX_PATH)
			{
				return;
			}
			wcscpy_s(name + 1, 32, L"amd_fidelityfx_vk.dll");
			const HMODULE module = LoadLibraryW(path);
			if (module == 0)
			{
				dxvk::Logger::info("SlFsr: no amd_fidelityfx_vk.dll");
				return;
			}
			m_pCreate = reinterpret_cast<PfnFfxCreateContext>(GetProcAddress(module, "ffxCreateContext"));
			m_pDestroy = reinterpret_cast<PfnFfxDestroyContext>(GetProcAddress(module, "ffxDestroyContext"));
			m_pDispatch = reinterpret_cast<PfnFfxDispatch>(GetProcAddress(module, "ffxDispatch"));
			m_loaded = m_pCreate != 0 && m_pDestroy != 0 && m_pDispatch != 0;
		}
	};

	const Library& GetLibrary()
	{
		static const Library s_library;
		return s_library;
	}

	// SART_FSRDEBUG: 1, FSR checks what it is given and says so in DXVK's log; 2, it also draws what it works with
	int GetDebugging()
	{
		static const char* const s_text = getenv("SART_FSRDEBUG");
		static const int s_debugging = s_text != 0 ? atoi(s_text) : 0;
		return s_debugging;
	}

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
}

// kept by the game and by the command lists that use it, so it goes when the GPU is done with it
struct SlFsrContext : public dxvk::RcObject
{
	ffxContext m_context = 0;
	unsigned int m_width = 0;
	unsigned int m_height = 0;
	unsigned int m_outputWidth = 0;
	unsigned int m_outputHeight = 0;
	bool m_failed = false;

	~SlFsrContext()
	{
		if (m_context != 0)
		{
			GetLibrary().m_pDestroy(&m_context, 0);
		}
	}
};

namespace dxvk
{
	// (a friend of the two classes: tools\setup.ps1, Update-DxvkSource)
	struct SlFsrAccess
	{
		enum { kColour, kDepth, kMotion, kReactive, kOutput, kImages };
		typedef std::array<Rc<DxvkImage>, kImages> Images;

		// on the command thread
		static void Record(DxvkContext* ctx, const Rc<SlFsrContext>& context, const SlFsrFrame& frame, const Images& images)
		{
			// written by a compute shader, which Direct3D 9's render targets aren't made for (once: it stays so)
			DxvkImageUsageInfo usage = {};
			usage.usage = VK_IMAGE_USAGE_STORAGE_BIT;
			usage.stages = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
			usage.access = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
			if (!ctx->ensureImageCompatibility(images[kOutput], usage))
			{
				Logger::err("SlFsr: the output can't be written");
				return;
			}
			for (uint32_t i = 0; i < kImages; ++i)
			{
				ctx->releaseExternalResource(images[i], GetLayout(i));
			}
			const Rc<DxvkCommandList> list = ctx->beginExternalRendering();
			list->track(context);

			ffxDispatchDescUpscale upscale = {};
			upscale.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
			upscale.commandList = list->getCmdBuffer(DxvkCmdBuffer::ExecBuffer);
			upscale.color = GetResource(images[kColour]->handle(), FFX_API_SURFACE_FORMAT_R16G16B16A16_FLOAT, frame.m_width, frame.m_height, false);
			upscale.depth = GetResource(images[kDepth]->handle(), FFX_API_SURFACE_FORMAT_R32_FLOAT, frame.m_width, frame.m_height, false);
			upscale.motionVectors = GetResource(images[kMotion]->handle(), FFX_API_SURFACE_FORMAT_R16G16B16A16_FLOAT, frame.m_width, frame.m_height, false);
			upscale.reactive = GetResource(images[kReactive]->handle(), FFX_API_SURFACE_FORMAT_R16_FLOAT, frame.m_width, frame.m_height, false);
			upscale.output = GetResource(images[kOutput]->handle(), FFX_API_SURFACE_FORMAT_R16G16B16A16_FLOAT, frame.m_outputWidth, frame.m_outputHeight, true);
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
			upscale.flags = GetDebugging() >= 2 ? FFX_UPSCALE_FLAG_DRAW_DEBUG_VIEW : 0;
			const ffxReturnCode_t result = GetLibrary().m_pDispatch(&context->m_context, &upscale.header);
			if (result != FFX_API_RETURN_OK)
			{
				Logger::err(str::format("SlFsr: ffxDispatch failed (", result, ")"));
			}
			list->m_cmd.execCommands = true;
			// (FSR binds descriptor sets of its own)
			list->invalidateDescriptorHeapBinding();
			for (uint32_t i = 0; i < kImages; ++i)
			{
				ctx->acquireExternalResource(images[i], GetLayout(i));
			}
		}

		static void Emit(D3D9DeviceEx* device, const Rc<SlFsrContext>& context, const SlFsrFrame& frame, const Images& images)
		{
			device->EmitCs([cContext = context, cFrame = frame, cImages = images](DxvkContext* ctx)
			{
				Record(ctx, cContext, cFrame, cImages);
			});
		}

	private:
		static VkImageLayout GetLayout(uint32_t image)
		{
			return image == kOutput ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		}
	};
}

bool SlFsr_IsAvailable()
{
	return GetLibrary().m_loaded;
}

bool SlFsr_Upscale(IDirect3DDevice9* direct3D, SlFsrContext*& context, const SlFsrFrame& frame)
{
	if (!SlFsr_IsAvailable())
	{
		return false;
	}
	dxvk::D3D9DeviceEx* const device = static_cast<dxvk::D3D9DeviceEx*>(direct3D);
	const dxvk::D3D9DeviceLock lock = device->LockDevice();
	if (context != 0 && (context->m_width != frame.m_width || context->m_height != frame.m_height ||
		context->m_outputWidth != frame.m_outputWidth || context->m_outputHeight != frame.m_outputHeight))
	{
		SlFsr_Release(context);
	}
	if (context == 0)
	{
		context = new SlFsrContext;
		context->incRef();
		context->m_width = frame.m_width;
		context->m_height = frame.m_height;
		context->m_outputWidth = frame.m_outputWidth;
		context->m_outputHeight = frame.m_outputHeight;

		ffxCreateBackendVKDesc backend = {};
		backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
		backend.vkDevice = device->GetDXVKDevice()->handle();
		backend.vkPhysicalDevice = device->GetDXVKDevice()->adapter()->handle();
		backend.vkDeviceProcAddr = GetFunction;
		g_pGetDeviceProcAddr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(device->GetDXVKDevice()->adapter()->vki()->sym("vkGetDeviceProcAddr"));
		ffxCreateContextDescUpscale upscale = {};
		upscale.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
		upscale.header.pNext = &backend.header;
		upscale.flags = FFX_UPSCALE_ENABLE_HIGH_DYNAMIC_RANGE | FFX_UPSCALE_ENABLE_AUTO_EXPOSURE;
		if (GetDebugging() != 0)
		{
			upscale.flags |= FFX_UPSCALE_ENABLE_DEBUG_CHECKING;
			upscale.fpMessage = OnMessage;
		}
		upscale.maxRenderSize.width = frame.m_width;
		upscale.maxRenderSize.height = frame.m_height;
		upscale.maxUpscaleSize.width = frame.m_outputWidth;
		upscale.maxUpscaleSize.height = frame.m_outputHeight;
		const ffxReturnCode_t result = GetLibrary().m_pCreate(&context->m_context, &upscale.header, 0);
		if (result != FFX_API_RETURN_OK)
		{
			dxvk::Logger::err(dxvk::str::format("SlFsr: ffxCreateContext failed (", result, ")"));
			context->m_context = 0;
			context->m_failed = true;
		}
		else
		{
			dxvk::Logger::info(dxvk::str::format("SlFsr: ", frame.m_width, "x", frame.m_height, " to ", frame.m_outputWidth, "x", frame.m_outputHeight));
		}
	}
	if (context->m_failed)
	{
		return false;
	}
	dxvk::SlFsrAccess::Images images;
	IDirect3DTexture9* const textures[dxvk::SlFsrAccess::kImages] = { frame.m_pColour, frame.m_pDepth, frame.m_pMotion, frame.m_pReactive, frame.m_pOutput };
	for (uint32_t i = 0; i < dxvk::SlFsrAccess::kImages; ++i)
	{
		dxvk::D3D9CommonTexture* const texture = textures[i] != 0 ? dxvk::GetCommonTexture(textures[i]) : 0;
		if (texture == 0 || texture->GetImage() == nullptr)
		{
			return false;
		}
		images[i] = texture->GetImage();
	}
	dxvk::SlFsrAccess::Emit(device, dxvk::Rc<SlFsrContext>(context), frame, images);
	return true;
}

void SlFsr_Release(SlFsrContext*& context)
{
	if (context != 0)
	{
		SlFsrContext* const released = context;
		context = 0;
		if (released->decRef() == 0)
		{
			delete released;
		}
	}
}

#else

#include "SlFsr.h"

bool SlFsr_IsAvailable()
{
	return false;
}

bool SlFsr_Upscale(IDirect3DDevice9*, SlFsrContext*&, const SlFsrFrame&)
{
	return false;
}

void SlFsr_Release(SlFsrContext*&)
{
}

#endif
