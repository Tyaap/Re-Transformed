// Not in the original game: Intel's XeSS, as one of the upscalers (see SlUpscaler.h). It runs on other makers' graphics
// cards too.

#ifdef _WIN64

#include "SlUpscalerLibrary.h"

#include <xess/xess_vk.h>

namespace
{
	struct Functions
	{
		decltype(&xessVKGetRequiredInstanceExtensions) m_pGetInstanceExtensions;
		decltype(&xessVKGetRequiredDeviceExtensions) m_pGetDeviceExtensions;
		decltype(&xessVKGetRequiredDeviceFeatures) m_pGetDeviceFeatures;
		decltype(&xessVKCreateContext) m_pCreate;
		decltype(&xessVKInit) m_pInit;
		decltype(&xessVKExecute) m_pExecute;
		decltype(&xessDestroyContext) m_pDestroy;
		decltype(&xessSetVelocityScale) m_pSetVelocityScale;
		decltype(&xessSetLoggingCallback) m_pSetLoggingCallback;
	};
	Functions g_functions = { };

	template <typename T>
	bool Find(HMODULE module, const char* name, T& function)
	{
		function = reinterpret_cast<T>(GetProcAddress(module, name));
		return function != 0;
	}

	void OnMessage(const char* message, xess_logging_level_t level)
	{
		const std::string text = std::string("SlXess: ") + message;
		if (level >= XESS_LOGGING_LEVEL_WARNING)
		{
			dxvk::Logger::warn(text);
		}
		else
		{
			dxvk::Logger::info(text);
		}
	}

	bool Check(xess_result_t result, const char* what)
	{
		// (above 0 are warnings)
		if (result != XESS_RESULT_SUCCESS)
		{
			dxvk::Logger::warn(dxvk::str::format("SlXess: ", what, ": ", static_cast<int>(result)));
		}
		return result >= XESS_RESULT_SUCCESS;
	}

	// The presets differ in the most they enlarge by, and take any size down to that
	xess_quality_settings_t GetQuality(const SlUpscalerFrame& frame)
	{
		const float ratio = std::max(static_cast<float>(frame.m_outputWidth) / static_cast<float>(frame.m_width),
			static_cast<float>(frame.m_outputHeight) / static_cast<float>(frame.m_height));
		// (a little over: sizes are whole pixels)
		return ratio <= 1.0f ? XESS_QUALITY_SETTING_AA : ratio <= 1.305f ? XESS_QUALITY_SETTING_ULTRA_QUALITY_PLUS :
			ratio <= 1.505f ? XESS_QUALITY_SETTING_ULTRA_QUALITY : ratio <= 1.705f ? XESS_QUALITY_SETTING_QUALITY :
			ratio <= 2.005f ? XESS_QUALITY_SETTING_BALANCED : ratio <= 2.305f ? XESS_QUALITY_SETTING_PERFORMANCE :
			XESS_QUALITY_SETTING_ULTRA_PERFORMANCE;
	}

	xess_vk_image_view_info GetImage(const SlUpscalerImage& image, unsigned int width, unsigned int height)
	{
		xess_vk_image_view_info info = {};
		info.imageView = image.m_view;
		info.image = image.m_image;
		info.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
		info.format = image.m_format;
		info.width = width;
		info.height = height;
		return info;
	}

	struct XessContext : public SlUpscalerContext
	{
		xess_context_handle_t m_context = 0;

		~XessContext()
		{
			const std::lock_guard<std::mutex> lock(SlUpscaler_GetMutex());
			g_functions.m_pDestroy(m_context);
		}

		bool Record(VkCommandBuffer commands, const SlUpscalerFrame& frame, const SlUpscalerImages& images) override
		{
			xess_vk_execute_params_t execute = {};
			execute.colorTexture = GetImage(images.m_images[SlUpscalerImages::kColour], frame.m_width, frame.m_height);
			execute.velocityTexture = GetImage(images.m_images[SlUpscalerImages::kMotion], frame.m_width, frame.m_height);
			execute.depthTexture = GetImage(images.m_images[SlUpscalerImages::kDepth], frame.m_width, frame.m_height);
			execute.responsivePixelMaskTexture = GetImage(images.m_images[SlUpscalerImages::kReactive], frame.m_width, frame.m_height);
			execute.outputTexture = GetImage(images.m_images[SlUpscalerImages::kOutput], frame.m_outputWidth, frame.m_outputHeight);
			execute.jitterOffsetX = frame.m_jitterX;
			execute.jitterOffsetY = frame.m_jitterY;
			execute.exposureScale = 1.0f;
			execute.resetHistory = frame.m_reset ? 1 : 0;
			execute.inputWidth = frame.m_width;
			execute.inputHeight = frame.m_height;
			return Check(g_functions.m_pExecute(m_context, commands, &execute), "xessVKExecute");
		}
	};

	class XessLibrary : public SlUpscalerLibrary
	{
	public:
		XessLibrary() : m_loaded(false)
		{
			const HMODULE module = SlUpscaler_Load(L"libxess.dll");
			m_loaded = module != 0 &&
				Find(module, "xessVKGetRequiredInstanceExtensions", g_functions.m_pGetInstanceExtensions) &&
				Find(module, "xessVKGetRequiredDeviceExtensions", g_functions.m_pGetDeviceExtensions) &&
				Find(module, "xessVKGetRequiredDeviceFeatures", g_functions.m_pGetDeviceFeatures) &&
				Find(module, "xessVKCreateContext", g_functions.m_pCreate) &&
				Find(module, "xessVKInit", g_functions.m_pInit) &&
				Find(module, "xessVKExecute", g_functions.m_pExecute) &&
				Find(module, "xessDestroyContext", g_functions.m_pDestroy) &&
				Find(module, "xessSetVelocityScale", g_functions.m_pSetVelocityScale) &&
				Find(module, "xessSetLoggingCallback", g_functions.m_pSetLoggingCallback);
		}

		const char* GetName() const override
		{
			return "XeSS";
		}

		bool IsLoaded() const override
		{
			return m_loaded;
		}

		bool AddInstanceExtensions(std::vector<std::string>& names) override
		{
			uint32_t count = 0;
			const char* const* extensions = 0;
			uint32_t version = 0;
			if (!Check(g_functions.m_pGetInstanceExtensions(&count, &extensions, &version), "xessVKGetRequiredInstanceExtensions"))
			{
				return false;
			}
			names.insert(names.end(), extensions, extensions + count);
			return true;
		}

		bool AddDeviceExtensions(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, uint32_t vendor, std::vector<std::string>& names) override
		{
			uint32_t count = 0;
			const char* const* extensions = 0;
			if (!Check(g_functions.m_pGetDeviceExtensions(vk.instance(), physical, &count, &extensions), "xessVKGetRequiredDeviceExtensions"))
			{
				return false;
			}
			names.insert(names.end(), extensions, extensions + count);
			return true;
		}

		bool AddDeviceFeatures(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, void*& chain) override
		{
			return Check(g_functions.m_pGetDeviceFeatures(vk.instance(), physical, &chain), "xessVKGetRequiredDeviceFeatures");
		}

		SlUpscalerContext* Create(dxvk::DxvkDevice& device, const SlUpscalerFrame& frame) override
		{
			xess_context_handle_t created = 0;
			if (!Check(g_functions.m_pCreate(device.adapter()->vki()->instance(), device.adapter()->handle(), device.handle(), &created), "xessVKCreateContext"))
			{
				return 0;
			}
			g_functions.m_pSetLoggingCallback(created, SlUpscaler_GetDebugging() != 0 ? XESS_LOGGING_LEVEL_DEBUG : XESS_LOGGING_LEVEL_WARNING, OnMessage);
			xess_vk_init_params_t init = {};
			init.outputResolution.x = frame.m_outputWidth;
			init.outputResolution.y = frame.m_outputHeight;
			init.qualitySetting = GetQuality(frame);
			init.initFlags = XESS_INIT_FLAG_RESPONSIVE_PIXEL_MASK | XESS_INIT_FLAG_ENABLE_AUTOEXPOSURE;
			if (!Check(g_functions.m_pInit(created, &init), "xessVKInit") ||
				!Check(g_functions.m_pSetVelocityScale(created, static_cast<float>(frame.m_width), static_cast<float>(frame.m_height)), "xessSetVelocityScale"))
			{
				g_functions.m_pDestroy(created);
				return 0;
			}
			XessContext* const context = new XessContext;
			context->m_context = created;
			return context;
		}

	private:
		bool m_loaded;
	};
}

SlUpscalerLibrary& SlXess_GetLibrary()
{
	static XessLibrary s_library;
	return s_library;
}

#endif
