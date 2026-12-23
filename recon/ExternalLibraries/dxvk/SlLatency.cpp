// Not in the original game: the graphics drivers' low latency modes, and frames' ends reported (see SlLatency.h).

#include "d3d9_device.h"
#include "d3d9_swapchain.h"

#include "SlLatency.h"
#include "SlLatencyDevice.h"
#include "SlUpscalerDevice.h"

namespace
{
	unsigned int g_setting = kSlLatency_Off;
	VkDevice g_device = VK_NULL_HANDLE;
	PFN_vkAntiLagUpdateAMD g_antiLagUpdate = nullptr;  // (0: Anti-Lag 2 is not used)
	std::atomic<bool> g_reflex = { false };
	bool g_reported = false;
	uint64_t g_presentedFrame = 0;  // render thread

	// Reflex goes through the window's swap chain, which the render thread hands on
	dxvk::mutex g_presenterMutex;
	dxvk::Rc<dxvk::Presenter> g_presenter;

	dxvk::Rc<dxvk::Presenter> GetPresenter()
	{
		const std::lock_guard<dxvk::mutex> lock(g_presenterMutex);
		return g_presenter;
	}

	void SetMarker(uint64_t frame, VkLatencyMarkerNV marker)
	{
		if (g_reflex)
		{
			const dxvk::Rc<dxvk::Presenter> presenter = GetPresenter();
			if (presenter != nullptr)
			{
				presenter->setLatencyMarker(frame, marker);
			}
		}
	}

	void UpdateAntiLag(uint64_t frame, VkAntiLagStageAMD stage)
	{
		VkAntiLagPresentationInfoAMD presentation = { VK_STRUCTURE_TYPE_ANTI_LAG_PRESENTATION_INFO_AMD };
		presentation.stage = stage;
		presentation.frameIndex = frame;
		VkAntiLagDataAMD data = { VK_STRUCTURE_TYPE_ANTI_LAG_DATA_AMD };
		data.mode = VK_ANTI_LAG_MODE_ON_AMD;
		data.pPresentationInfo = &presentation;
		g_antiLagUpdate(g_device, &data);
	}

	// The thread the driver's wait holds up, in place of the game's, whose ticks go on
	class Waiter
	{
	public:
		void Request(uint64_t frame, void (*ready)(unsigned __int64))
		{
			const std::lock_guard<dxvk::mutex> lock(m_mutex);
			m_requested = frame;
			m_ready = ready;
			if (!m_running)
			{
				m_running = true;
				dxvk::thread([this] { Run(); }).detach();
			}
			m_condition.notify_one();
		}

	private:
		void Run()
		{
			dxvk::env::setThreadName("latency");
			uint64_t done = 0;
			for (;;)
			{
				uint64_t frame;
				void (*ready)(unsigned __int64);
				{
					std::unique_lock<dxvk::mutex> lock(m_mutex);
					m_condition.wait(lock, [this, done] { return m_requested != done; });
					frame = m_requested;
					ready = m_ready;
				}
				if (g_antiLagUpdate != nullptr)
				{
					UpdateAntiLag(frame, VK_ANTI_LAG_STAGE_INPUT_AMD);
				}
				else
				{
					const dxvk::Rc<dxvk::Presenter> presenter = GetPresenter();
					if (presenter != nullptr)
					{
						presenter->latencySleep();
					}
				}
				done = frame;
				ready(frame);
			}
		}

		dxvk::mutex m_mutex;
		dxvk::condition_variable m_condition;
		uint64_t m_requested = 0;
		void (*m_ready)(unsigned __int64) = nullptr;
		bool m_running = false;
	};

	Waiter& GetWaiter()
	{
		// (never destroyed: its thread runs until the game's end)
		static Waiter* const waiter = new Waiter;
		return *waiter;
	}

	// tells the game when the GPU gets to it
	struct FrameSignal final : public dxvk::sync::Signal
	{
		explicit FrameSignal(void (*finished)(unsigned __int64)) : m_finished(finished) { }

		uint64_t value() const override { return 0u; }
		void signal(uint64_t value) override { m_finished(value); }
		void wait(uint64_t) override { }

		void (*m_finished)(unsigned __int64);
	};
}

namespace dxvk
{
	// (a friend of D3D9DeviceEx and D3D9SwapChainEx: tools\setup.ps1, Update-DxvkSource)
	struct SlLatencyAccess
	{
		static Rc<Presenter> GetPresenter(D3D9DeviceEx* device)
		{
			D3D9SwapChainEx* const swapChain = device->m_implicitSwapchain.ptr();
			return swapChain != nullptr && swapChain->m_wctx != nullptr ? swapChain->m_wctx->presenter : nullptr;
		}

		static void EmitSignal(D3D9DeviceEx* device, const Rc<sync::Signal>& signal, uint64_t frame)
		{
			device->EmitCs([cSignal = signal, cFrame = frame](DxvkContext* ctx)
			{
				ctx->signal(cSignal, cFrame);
			});
		}

		static void EmitRenderStart(D3D9DeviceEx* device, uint64_t frame)
		{
			device->EmitCs([cFrame = frame](DxvkContext*)
			{
				SetMarker(cFrame, VK_LATENCY_MARKER_RENDERSUBMIT_START_NV);
			});
		}
	};
}

void SlLatency_Choose(unsigned int setting)
{
	g_setting = setting;
}

bool SlLatency_IsDriver()
{
	return g_antiLagUpdate != nullptr || g_reflex;
}

VkResult SlLatency_CreateDevice(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, const VkDeviceCreateInfo& info, VkDevice* device)
{
	g_antiLagUpdate = nullptr;
	if (g_setting == kSlLatency_Driver)
	{
		uint32_t count = 0;
		vk.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
		std::vector<VkExtensionProperties> properties(count);
		vk.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, properties.data());
		VkPhysicalDeviceAntiLagFeaturesAMD antiLag = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ANTI_LAG_FEATURES_AMD };
		if (std::any_of(properties.begin(), properties.end(), [](const VkExtensionProperties& p) { return std::strcmp(p.extensionName, VK_AMD_ANTI_LAG_EXTENSION_NAME) == 0; }))
		{
			VkPhysicalDeviceFeatures2 features = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &antiLag };
			vk.vkGetPhysicalDeviceFeatures2(physical, &features);
		}
		if (antiLag.antiLag)
		{
			std::vector<const char*> extensions(info.ppEnabledExtensionNames, info.ppEnabledExtensionNames + info.enabledExtensionCount);
			extensions.push_back(VK_AMD_ANTI_LAG_EXTENSION_NAME);
			antiLag.pNext = const_cast<void*>(info.pNext);
			VkDeviceCreateInfo added = info;
			added.pNext = &antiLag;
			added.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
			added.ppEnabledExtensionNames = extensions.data();
			const VkResult result = SlUpscaler_CreateDevice(vk, physical, added, device);
			if (result == VK_SUCCESS)
			{
				const PFN_vkGetDeviceProcAddr getAddress = reinterpret_cast<PFN_vkGetDeviceProcAddr>(
					reinterpret_cast<void*>(GetProcAddress(GetModuleHandleA("vulkan-1.dll"), "vkGetDeviceProcAddr")));
				g_device = *device;
				g_antiLagUpdate = getAddress != nullptr ? reinterpret_cast<PFN_vkAntiLagUpdateAMD>(getAddress(*device, "vkAntiLagUpdateAMD")) : nullptr;
				return result;
			}
			dxvk::Logger::warn("SlLatency: no device with Anti-Lag 2, trying without");
		}
	}
	return SlUpscaler_CreateDevice(vk, physical, info, device);
}

void SlLatency_RequestFrame(unsigned __int64 frame, void (*ready)(unsigned __int64 frame))
{
	GetWaiter().Request(frame, ready);
}

void SlLatency_BeginBuild(unsigned __int64 frame)
{
	SetMarker(frame, VK_LATENCY_MARKER_SIMULATION_START_NV);
	SetMarker(frame, VK_LATENCY_MARKER_INPUT_SAMPLE_NV);
}

void SlLatency_EndBuild(unsigned __int64 frame)
{
	SetMarker(frame, VK_LATENCY_MARKER_SIMULATION_END_NV);
}

void SlLatency_BeginRender(IDirect3DDevice9* direct3D, unsigned __int64 frame)
{
	if (g_reflex)
	{
		dxvk::D3D9DeviceEx* const device = static_cast<dxvk::D3D9DeviceEx*>(direct3D);
		const dxvk::D3D9DeviceLock lock = device->LockDevice();
		dxvk::SlLatencyAccess::EmitRenderStart(device, frame);
	}
}

void SlLatency_BeforePresent(IDirect3DDevice9* direct3D, unsigned __int64 frame, void (*finished)(unsigned __int64 frame))
{
	dxvk::D3D9DeviceEx* const device = static_cast<dxvk::D3D9DeviceEx*>(direct3D);
	const dxvk::D3D9DeviceLock lock = device->LockDevice();
	if (g_setting == kSlLatency_Driver && g_antiLagUpdate == nullptr && device->GetDXVKDevice()->features().nvLowLatency2)
	{
		const dxvk::Rc<dxvk::Presenter> presenter = dxvk::SlLatencyAccess::GetPresenter(device);
		if (presenter != nullptr)
		{
			// (it keeps what it has when nothing changes)
			VkLatencySleepModeInfoNV mode = { VK_STRUCTURE_TYPE_LATENCY_SLEEP_MODE_INFO_NV };
			mode.lowLatencyMode = VK_TRUE;
			// (the GPU's clocks kept up, for more power used: Reflex's "On + Boost")
			mode.lowLatencyBoost = VK_TRUE;
			presenter->setLatencySleepMode(mode);
			const std::lock_guard<dxvk::mutex> presenterLock(g_presenterMutex);
			g_presenter = presenter;
		}
		g_reflex = presenter != nullptr;
	}
	if (!g_reported && g_setting != kSlLatency_Off)
	{
		g_reported = true;
		dxvk::Logger::info(dxvk::str::format("SlLatency: ", g_antiLagUpdate != nullptr ? "AMD Anti-Lag 2" : g_reflex ? "NVIDIA Reflex" : "the game's own"));
	}
	g_presentedFrame = SlLatency_IsDriver() ? frame : 0;
	dxvk::SlLatencyAccess::EmitSignal(device, new FrameSignal(finished), frame);
}

uint64_t SlLatency_GetPresentedFrame()
{
	return std::exchange(g_presentedFrame, 0);
}

void SlLatency_BeforeQueuePresent(dxvk::Presenter& presenter, uint64_t frame)
{
	if (frame == 0)
	{
		return;
	}
	if (g_antiLagUpdate != nullptr)
	{
		UpdateAntiLag(frame, VK_ANTI_LAG_STAGE_PRESENT_AMD);
	}
	else
	{
		presenter.setLatencyMarker(frame, VK_LATENCY_MARKER_RENDERSUBMIT_END_NV);
	}
}
