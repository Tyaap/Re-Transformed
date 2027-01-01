// Not in the original game: upscalers' commands in DXVK's command buffers (see SlUpscaler.h).

#include "SlUpscalerDevice.h"
#include "SlUpscaler.h"
#include "SlRayTracingDevice.h"

#ifdef _WIN64

#include "d3d9_device.h"
#include "d3d9_texture.h"

#include "SlUpscalerLibrary.h"

namespace
{
	SlUpscalerLibrary* g_pLibrary = 0;  // the chosen one, when it is loaded
	bool g_usable = false;              // the instance and the device have what it needs
	bool g_retry = false;

	void GiveUp(const char* why)
	{
		dxvk::Logger::warn(dxvk::str::format("SlUpscaler: ", g_pLibrary->GetName(), " can't be used: ", why));
		g_usable = false;
	}

	// the views of one frame's images, which go when the GPU is done with them
	struct Views : public dxvk::RcObject
	{
		dxvk::Rc<dxvk::vk::DeviceFn> m_vk;
		VkImageView m_views[SlUpscalerImages::kCount] = { };

		~Views()
		{
			for (VkImageView view : m_views)
			{
				m_vk->vkDestroyImageView(m_vk->device(), view, nullptr);
			}
		}
	};
}

std::mutex& SlUpscaler_GetMutex()
{
	static std::mutex s_mutex;
	return s_mutex;
}

HMODULE SlUpscaler_Load(const wchar_t* name)
{
	wchar_t path[MAX_PATH];
	const DWORD length = GetModuleFileNameW(0, path, MAX_PATH);
	wchar_t* const file = length != 0 && length < MAX_PATH ? wcsrchr(path, L'\\') : 0;
	if (file == 0 || wcscpy_s(file + 1, MAX_PATH - (file + 1 - path), name) != 0)
	{
		return 0;
	}
	const HMODULE module = LoadLibraryW(path);
	if (module == 0)
	{
		dxvk::Logger::warn(dxvk::str::format("SlUpscaler: no ", dxvk::str::fromws(name)));
	}
	return module;
}

int SlUpscaler_GetDebugging()
{
	static const char* const s_text = getenv("SART_UPSCALERDEBUG");
	static const int s_debugging = s_text != 0 ? atoi(s_text) : 0;
	return s_debugging;
}

void SlUpscaler_Choose(unsigned int upscaler)
{
	SlUpscalerLibrary* const library = upscaler == kSlUpscaler_FSR ? &SlFsr_GetLibrary() :
		upscaler == kSlUpscaler_DLSS ? &SlDlss_GetLibrary() : upscaler == kSlUpscaler_XeSS ? &SlXess_GetLibrary() : 0;
	g_pLibrary = library != 0 && library->IsLoaded() ? library : 0;
	g_usable = g_pLibrary != 0;
}

bool SlUpscaler_IsWithoutDescriptorHeap()
{
	return g_usable && g_pLibrary == &SlDlss_GetLibrary();
}

void SlUpscaler_AddInstanceExtensions(const SlUpscalerExtensions& supported, SlUpscalerExtensions& enabled)
{
	if (!g_usable)
	{
		return;
	}
	const std::lock_guard<std::mutex> lock(SlUpscaler_GetMutex());
	std::vector<std::string> names;
	if (!g_pLibrary->AddInstanceExtensions(names))
	{
		GiveUp("no instance extensions");
		return;
	}
	for (const std::string& name : names)
	{
		if (supported.find(dxvk::vk::makeExtension(name.c_str())) == supported.end())
		{
			GiveUp(name.c_str());
			return;
		}
	}
	for (const std::string& name : names)
	{
		enabled.insert(*supported.find(dxvk::vk::makeExtension(name.c_str())));
	}
}

VkResult SlUpscaler_CreateDevice(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, const VkDeviceCreateInfo& info, VkDevice* device)
{
	g_retry = false;
	if (!g_usable)
	{
		return SlRayTracing_CreateDevice(vk, physical, info, device);
	}
	const std::lock_guard<std::mutex> lock(SlUpscaler_GetMutex());
	std::vector<std::string> names;
	VkPhysicalDeviceProperties card;
	vk.vkGetPhysicalDeviceProperties(physical, &card);
	if (!g_pLibrary->AddDeviceExtensions(vk, physical, card.vendorID, names))
	{
		GiveUp("not this graphics card or driver");
		return SlRayTracing_CreateDevice(vk, physical, info, device);
	}
	uint32_t count = 0;
	vk.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
	std::vector<VkExtensionProperties> properties(count);
	vk.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, properties.data());
	const SlUpscalerExtensions supported(properties.begin(), properties.end());
	std::vector<const char*> extensions(info.ppEnabledExtensionNames, info.ppEnabledExtensionNames + info.enabledExtensionCount);
	for (const std::string& name : names)
	{
		if (supported.find(dxvk::vk::makeExtension(name.c_str())) == supported.end())
		{
			GiveUp(name.c_str());
			return SlRayTracing_CreateDevice(vk, physical, info, device);
		}
		if (std::none_of(extensions.begin(), extensions.end(), [&name](const char* enabled) { return name == enabled; }))
		{
			extensions.push_back(name.c_str());
			dxvk::Logger::info(dxvk::str::format("SlUpscaler: ", g_pLibrary->GetName(), " needs ", name));
		}
	}
	VkPhysicalDeviceFeatures2 features = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, const_cast<void*>(info.pNext) };
	features.features = *info.pEnabledFeatures;
	void* chain = &features;
	VkResult result = VK_ERROR_FEATURE_NOT_PRESENT;
	// (this may write into DXVK's own features, so when it goes wrong DXVK starts again)
	if (g_pLibrary->AddDeviceFeatures(vk, physical, chain))
	{
		VkDeviceCreateInfo added = info;
		added.pNext = chain;
		added.pEnabledFeatures = nullptr;
		added.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
		added.ppEnabledExtensionNames = extensions.data();
		result = SlRayTracing_CreateDevice(vk, physical, added, device);
	}
	if (result != VK_SUCCESS)
	{
		GiveUp("the device lacks a feature");
		g_retry = true;
	}
	return result;
}

bool SlUpscaler_IsRetry()
{
	const bool retry = g_retry;
	g_retry = false;
	return retry;
}

namespace dxvk
{
	// (a friend of D3D9DeviceEx and DxvkCommandList: tools\setup.ps1, Update-DxvkSource)
	struct SlUpscalerAccess
	{
		typedef std::array<Rc<DxvkImage>, SlUpscalerImages::kCount> Images;

		// on the command thread
		static void Record(DxvkContext* ctx, const Rc<DxvkDevice>& device, const Rc<SlUpscalerContext>& context, const SlUpscalerFrame& frame, const Images& images)
		{
			// written by a compute shader, which Direct3D 9's render targets aren't made for (once: it stays so)
			DxvkImageUsageInfo usage = {};
			usage.usage = VK_IMAGE_USAGE_STORAGE_BIT;
			usage.stages = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
			usage.access = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
			if (!ctx->ensureImageCompatibility(images[SlUpscalerImages::kOutput], usage))
			{
				Logger::err("SlUpscaler: the output can't be written");
				context->m_failed = true;
				return;
			}
			const Rc<Views> views = new Views;
			views->m_vk = device->vkd();
			SlUpscalerImages given;
			for (uint32_t i = 0; i < SlUpscalerImages::kCount; ++i)
			{
				// (views made here, not DXVK's, which depend on how it binds its descriptors)
				VkImageViewUsageCreateInfo viewUsage = { VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO };
				viewUsage.usage = i == SlUpscalerImages::kOutput ? VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT : VK_IMAGE_USAGE_SAMPLED_BIT;
				VkImageViewCreateInfo view = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, &viewUsage };
				view.image = images[i]->handle();
				view.viewType = VK_IMAGE_VIEW_TYPE_2D;
				view.format = images[i]->info().format;
				view.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
				if (views->m_vk->vkCreateImageView(views->m_vk->device(), &view, nullptr, &views->m_views[i]) != VK_SUCCESS)
				{
					Logger::err("SlUpscaler: no image view");
					context->m_failed = true;
					return;
				}
				given.m_images[i].m_image = view.image;
				given.m_images[i].m_view = views->m_views[i];
				given.m_images[i].m_format = view.format;
			}
			for (uint32_t i = 0; i < SlUpscalerImages::kCount; ++i)
			{
				ctx->releaseExternalResource(images[i], GetLayout(i));
			}
			const Rc<DxvkCommandList> list = ctx->beginExternalRendering();
			list->track(context);
			list->track(views);
			{
				const std::lock_guard<std::mutex> lock(SlUpscaler_GetMutex());
				if (!context->Record(list->getCmdBuffer(DxvkCmdBuffer::ExecBuffer), frame, given))
				{
					context->m_failed = true;
				}
			}
			list->m_cmd.execCommands = true;
			// (they bind descriptor sets of their own)
			list->invalidateDescriptorHeapBinding();
			for (uint32_t i = 0; i < SlUpscalerImages::kCount; ++i)
			{
				ctx->acquireExternalResource(images[i], GetLayout(i));
			}
		}

		static void Emit(D3D9DeviceEx* device, const Rc<SlUpscalerContext>& context, const SlUpscalerFrame& frame, const Images& images)
		{
			device->EmitCs([cDevice = device->GetDXVKDevice(), cContext = context, cFrame = frame, cImages = images](DxvkContext* ctx)
			{
				Record(ctx, cDevice, cContext, cFrame, cImages);
			});
		}

		static SlUpscalerContext* Create(D3D9DeviceEx* device, const SlUpscalerFrame& frame)
		{
			// (XeSS uploads its data through the device's queue)
			device->SynchronizeCsThread(DxvkCsThread::SynchronizeAll);
			const Rc<DxvkDevice> dxvkDevice = device->GetDXVKDevice();
			dxvkDevice->lockSubmission();
			SlUpscalerContext* context;
			{
				const std::lock_guard<std::mutex> lock(SlUpscaler_GetMutex());
				context = g_pLibrary->Create(*dxvkDevice, frame);
			}
			dxvkDevice->unlockSubmission();
			return context;
		}

	private:
		static VkImageLayout GetLayout(uint32_t image)
		{
			return image == SlUpscalerImages::kOutput ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		}
	};
}

bool SlUpscaler_IsAvailable()
{
	return g_usable;
}

bool SlUpscaler_Upscale(IDirect3DDevice9* direct3D, SlUpscalerContext*& context, const SlUpscalerFrame& frame)
{
	if (!SlUpscaler_IsAvailable())
	{
		return false;
	}
	dxvk::D3D9DeviceEx* const device = static_cast<dxvk::D3D9DeviceEx*>(direct3D);
	const dxvk::D3D9DeviceLock lock = device->LockDevice();
	if (context != 0 && (context->m_width != frame.m_width || context->m_height != frame.m_height ||
		context->m_outputWidth != frame.m_outputWidth || context->m_outputHeight != frame.m_outputHeight))
	{
		SlUpscaler_Release(context);
	}
	if (context == 0)
	{
		context = dxvk::SlUpscalerAccess::Create(device, frame);
		if (context == 0)
		{
			return false;
		}
		context->incRef();
		context->m_width = frame.m_width;
		context->m_height = frame.m_height;
		context->m_outputWidth = frame.m_outputWidth;
		context->m_outputHeight = frame.m_outputHeight;
		dxvk::Logger::info(dxvk::str::format("SlUpscaler: ", g_pLibrary->GetName(), " ", frame.m_width, "x", frame.m_height, " to ", frame.m_outputWidth, "x", frame.m_outputHeight));
	}
	// (found out on the command thread, about a frame ago)
	if (context->m_failed)
	{
		return false;
	}
	dxvk::SlUpscalerAccess::Images images;
	IDirect3DTexture9* const textures[SlUpscalerImages::kCount] = { frame.m_pColour, frame.m_pDepth, frame.m_pMotion, frame.m_pReactive, frame.m_pOutput };
	for (uint32_t i = 0; i < SlUpscalerImages::kCount; ++i)
	{
		dxvk::D3D9CommonTexture* const texture = textures[i] != 0 ? dxvk::GetCommonTexture(textures[i]) : 0;
		if (texture == 0 || texture->GetImage() == nullptr)
		{
			return false;
		}
		images[i] = texture->GetImage();
	}
	dxvk::SlUpscalerAccess::Emit(device, dxvk::Rc<SlUpscalerContext>(context), frame, images);
	return true;
}

void SlUpscaler_Release(SlUpscalerContext*& context)
{
	if (context != 0)
	{
		SlUpscalerContext* const released = context;
		context = 0;
		if (released->decRef() == 0)
		{
			delete released;
		}
	}
}

#else

void SlUpscaler_Choose(unsigned int)
{
}

bool SlUpscaler_IsWithoutDescriptorHeap()
{
	return false;
}

void SlUpscaler_AddInstanceExtensions(const SlUpscalerExtensions&, SlUpscalerExtensions&)
{
}

VkResult SlUpscaler_CreateDevice(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, const VkDeviceCreateInfo& info, VkDevice* device)
{
	return SlRayTracing_CreateDevice(vk, physical, info, device);
}

bool SlUpscaler_IsRetry()
{
	return false;
}

bool SlUpscaler_IsAvailable()
{
	return false;
}

bool SlUpscaler_Upscale(IDirect3DDevice9*, SlUpscalerContext*&, const SlUpscalerFrame&)
{
	return false;
}

void SlUpscaler_Release(SlUpscalerContext*&)
{
}

#endif
