#pragma once
// Not in the original game: called where DXVK makes its Vulkan device (SlUpscaler.cpp) and its memory
// (tools\setup.ps1, Update-DxvkSource), for what tracing rays needs of them (see SlRayTracing.h).

#include "dxvk_include.h"

// vkCreateDevice, with the ray tracing extensions and features added where the card has them
VkResult SlRayTracing_CreateDevice(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, const VkDeviceCreateInfo& info, VkDevice* device);
// what DXVK's buffers are also used for then (0: nothing)
VkBufferUsageFlags SlRayTracing_GetBufferUsage();
