#pragma once
// Not in the original game: what SlUpscaler.cpp asks of each upscaler. 64-bit only.

#include "d3d9_device.h"

#include "SlUpscaler.h"

struct SlUpscalerImage
{
	VkImage m_image;
	VkImageView m_view;
	VkFormat m_format;
};

// The inputs are in VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL and the output in VK_IMAGE_LAYOUT_GENERAL, for compute shaders
struct SlUpscalerImages
{
	enum { kColour, kDepth, kMotion, kReactive, kOutput, kCount };
	SlUpscalerImage m_images[kCount];
};

// Kept by the game and by the command lists that use it, so it goes when the GPU is done with it. Every call into a
// library, the destructor's too, is made with SlUpscaler_GetMutex() held: they come from several of DXVK's threads
struct SlUpscalerContext : public dxvk::RcObject
{
	unsigned int m_width = 0;
	unsigned int m_height = 0;
	unsigned int m_outputWidth = 0;
	unsigned int m_outputHeight = 0;
	std::atomic<bool> m_failed = { false };

	virtual ~SlUpscalerContext() { }
	// on the command thread; false when it failed
	virtual bool Record(VkCommandBuffer commands, const SlUpscalerFrame& frame, const SlUpscalerImages& images) = 0;
};

class SlUpscalerLibrary
{
public:
	virtual const char* GetName() const = 0;
	virtual bool IsLoaded() const = 0;
	// Names are added. False when the upscaler can't be used
	virtual bool AddInstanceExtensions(std::vector<std::string>& names) { return true; }
	virtual bool AddDeviceExtensions(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, uint32_t vendor, std::vector<std::string>& names) { return true; }
	// After AddDeviceExtensions. chain: VkDeviceCreateInfo's, which starts with a VkPhysicalDeviceFeatures2
	virtual bool AddDeviceFeatures(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, void*& chain) { return true; }
	// The device's submission queue is free and nothing is being recorded. 0 when it failed
	virtual SlUpscalerContext* Create(dxvk::DxvkDevice& device, const SlUpscalerFrame& frame) = 0;
};

SlUpscalerLibrary& SlFsr_GetLibrary();
SlUpscalerLibrary& SlDlss_GetLibrary();
SlUpscalerLibrary& SlXess_GetLibrary();

std::mutex& SlUpscaler_GetMutex();
// a DLL from beside the exe and nowhere else; 0 without it, which DXVK's log says
HMODULE SlUpscaler_Load(const wchar_t* name);
// SART_UPSCALERDEBUG: 1, the library checks what it is given and says so in DXVK's log; 2, FSR also draws what it works with
int SlUpscaler_GetDebugging();
