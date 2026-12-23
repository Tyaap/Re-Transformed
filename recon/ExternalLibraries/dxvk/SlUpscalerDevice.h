#pragma once
// Not in the original game: called from DXVK's source where it makes its Vulkan instance and device
// (tools\setup.ps1, Update-DxvkSource), for what the chosen upscaler needs of them (see SlUpscaler.h).

#include <set>
#include <vector>

#include "dxvk_include.h"

typedef std::set<VkExtensionProperties, dxvk::vk::SortExtension> SlUpscalerExtensions;

void SlUpscaler_AddInstanceExtensions(const SlUpscalerExtensions& supported, SlUpscalerExtensions& enabled);
// vkCreateDevice, with the upscaler's extensions and features added
VkResult SlUpscaler_CreateDevice(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, const VkDeviceCreateInfo& info, VkDevice* device);
// whether the device could not be made because of them: true once, and it is then made without
bool SlUpscaler_IsRetry();
