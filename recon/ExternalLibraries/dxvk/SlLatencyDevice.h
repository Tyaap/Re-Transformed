#pragma once
// Not in the original game: called from DXVK's source (tools\setup.ps1, Update-DxvkSource) for the drivers' low latency
// modes (see SlLatency.h).

#include "dxvk_include.h"

namespace dxvk { class Presenter; }

// vkCreateDevice (SlUpscaler_CreateDevice), with Anti-Lag 2 turned on when it is wanted and the driver has it
VkResult SlLatency_CreateDevice(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, const VkDeviceCreateInfo& info, VkDevice* device);
// the frame being presented, on the thread that calls Present (0: none, or the driver's mode is not used)
uint64_t SlLatency_GetPresentedFrame();
// just before vkQueuePresentKHR, on its thread
void SlLatency_BeforeQueuePresent(dxvk::Presenter& presenter, uint64_t frame);
