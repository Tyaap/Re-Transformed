// Not in the original game: ray tracing in DXVK's command buffers (see SlRayTracing.h).

#include "SlRayTracingDevice.h"
#include "SlRayTracing.h"

SlRayStats g_SlRayTracing_stats = { };
extern const float g_SlRayTracing_probeSpacing[SlRayBounced::kLevels] = { 12.0f, 48.0f, 192.0f };  // (SlRays.comp has them too)

#ifdef _WIN64

#include "d3d9_buffer.h"
#include "d3d9_device.h"
#include "d3d9_texture.h"

#include "SlRays.h"
#include <thread>

namespace
{
	const char* const kExtensions[] = { VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME, VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME };

	const VkBufferUsageFlags kInputUsage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
	const VkBufferUsageFlags kStorageUsage = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR;
	// (on the card where the processor can write there: DXVK takes the computer's when it can't)
	const VkMemoryPropertyFlags kUploadMemory = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

	const uint32_t kRefits = 60;  // pictures a mesh that moves is refitted for between whole builds

	bool g_wanted = false;     // the setting
	bool g_usable = false;     // the device has what it needs
	VkDeviceSize g_scratchAlignment = 256;
	double g_timestampPeriod = 0.0;  // ns

	// the GPU's time of each part, added up as the pictures are done (SlRayTracing_TakeTimes)
	enum { kTime_Meshes, kTime_Scene, kTime_Rays, kTime_Soft, kTime_Occlusion, kTime_Reflections, kTime_Bounced, kTime_Shine, kTime_Lamps, kTime_Water, kTimes };
	std::mutex g_timesMutex;
	double g_times[kTimes] = { };
	unsigned int g_timedPictures[kTimes] = { };
	bool g_timed = false;  // (from the first time they are asked for)

	// the constants of SlRays.comp
	struct FrameConstants
	{
		float m_eye[3];
		float m_right[3];
		float m_up[3];
		float m_forward[3];
		float m_light[3];
		float m_depthScale[2];
		uint32_t m_size[2];
		VkDeviceAddress m_surfaces;
		VkDeviceAddress m_distances;
		VkDeviceAddress m_lights;
		float m_softness;
		float m_radius;
		float m_sun[3];
		float m_ambient[3];
		float m_bounced[3];
		float m_bouncedFrom[3];
		float m_bouncedScale[3];
		uint32_t m_lampCount;
		VkDeviceAddress m_lamps;
		uint32_t m_levels;
		VkDeviceAddress m_probes;
		VkDeviceAddress m_updates;
		int32_t m_corners[SlRayBounced::kLevels][3];
		float m_sky[4][3];
		float m_settle;
		float m_diffuse[4];
		float m_specular[4];
		VkDeviceAddress m_tiles;
		uint32_t m_quality;
		uint32_t m_lampShadows;
	};
	const VkDeviceSize kProbeSize = 368;
	// SlRays.comp's steps
	enum { kStep_Distance, kStep_Blur, kStep_Smooth, kStep_Occlusion, kStep_Reflections, kStep_ReflectionsShown, kStep_Probes, kStep_Bounced, kStep_Settle, kStep_Shine, kStep_ShineShown, kStep_BouncedSome, kStep_Lamps, kStep_LampsShown, kStep_Water, kStep_WaterShown, kSteps };
	struct Surface
	{
		VkDeviceAddress m_vertices;
		VkDeviceAddress m_indices;
		float m_texTransform[6];
		float m_threshold;
		uint32_t m_holes;
		uint32_t m_indexSize;
		uint32_t m_image;
		float m_colour[3];
		uint32_t m_unlit;
		uint32_t m_paint;
		uint32_t m_paintSphere;
		float m_texCoordsPerUnit;
	};
	const uint32_t kImages = 2048;  // the most textures a picture may use (the others are taken as solid, or without colours)
	const uint32_t kNoImage = 0xFFFFFFFF;
	const uint32_t kVolumes = 3;
	const VkDeviceSize kInstancesOffset = 512;
	static_assert(sizeof(FrameConstants) <= kInstancesOffset, "the constants before the instances");

	VkDeviceSize Align(VkDeviceSize size, VkDeviceSize alignment)
	{
		return (size + alignment - 1) / alignment * alignment;
	}

	// the functions DXVK doesn't use itself
	struct Functions
	{
		PFN_vkCreateAccelerationStructureKHR m_create = nullptr;
		PFN_vkDestroyAccelerationStructureKHR m_destroy = nullptr;
		PFN_vkGetAccelerationStructureBuildSizesKHR m_getSizes = nullptr;
		PFN_vkGetAccelerationStructureDeviceAddressKHR m_getAddress = nullptr;
		PFN_vkCmdBuildAccelerationStructuresKHR m_build = nullptr;
	};

	// what all of a device's rays go by
	struct Tracer : public dxvk::RcObject
	{
		dxvk::Rc<dxvk::vk::DeviceFn> m_vk;
		Functions m_functions;
		VkDescriptorSetLayout m_setLayout = VK_NULL_HANDLE;
		VkDescriptorSetLayout m_imagesLayout = VK_NULL_HANDLE;  // of the second set: the textures, one for all that is drawn of a view
		VkPipelineLayout m_layout = VK_NULL_HANDLE;
		VkSampler m_sampler = VK_NULL_HANDLE;
		VkSampler m_imageSamplers[2] = { };  // repeated, clamped
		VkPipeline m_steps[kSteps] = { };
		std::atomic<bool> m_failed = { false };
		std::atomic<bool> m_ready = { false };  // the pipelines are made

		~Tracer()
		{
			const VkDevice device = m_vk->device();
			for (VkPipeline step : m_steps)
			{
				m_vk->vkDestroyPipeline(device, step, nullptr);
			}
			m_vk->vkDestroySampler(device, m_sampler, nullptr);
			m_vk->vkDestroySampler(device, m_imageSamplers[0], nullptr);
			m_vk->vkDestroySampler(device, m_imageSamplers[1], nullptr);
			m_vk->vkDestroyPipelineLayout(device, m_layout, nullptr);
			m_vk->vkDestroyDescriptorSetLayout(device, m_setLayout, nullptr);
			m_vk->vkDestroyDescriptorSetLayout(device, m_imagesLayout, nullptr);
		}

		template <typename T> void Load(T& function, const char* name)
		{
			function = reinterpret_cast<T>(m_vk->sym(name));
			if (function == nullptr)
			{
				throw dxvk::DxvkError(dxvk::str::format("no ", name));
			}
		}

		static void Check(VkResult result, const char* what)
		{
			if (result != VK_SUCCESS)
			{
				throw dxvk::DxvkError(dxvk::str::format(what, ": ", result));
			}
		}

		explicit Tracer(const dxvk::Rc<dxvk::vk::DeviceFn>& vk) : m_vk(vk)
		{
			Load(m_functions.m_create, "vkCreateAccelerationStructureKHR");
			Load(m_functions.m_destroy, "vkDestroyAccelerationStructureKHR");
			Load(m_functions.m_getSizes, "vkGetAccelerationStructureBuildSizesKHR");
			Load(m_functions.m_getAddress, "vkGetAccelerationStructureDeviceAddressKHR");
			Load(m_functions.m_build, "vkCmdBuildAccelerationStructuresKHR");
		}

		void MakePipeline()
		{
			const VkDevice device = m_vk->device();
			const VkDescriptorSetLayoutBinding bindings[] =
			{
				{ 0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT },
				{ 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT },
				{ 2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT },
				{ 3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT },
				{ 4, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT },
				{ 5, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kVolumes, VK_SHADER_STAGE_COMPUTE_BIT },
			};
			const VkDescriptorBindingFlags sometimes = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
			const VkDescriptorBindingFlags flags[] = { 0, 0, 0, sometimes, sometimes, sometimes };
			VkDescriptorSetLayoutBindingFlagsCreateInfo bindingFlags = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO };
			bindingFlags.bindingCount = static_cast<uint32_t>(std::size(flags));
			bindingFlags.pBindingFlags = flags;
			VkDescriptorSetLayoutCreateInfo set = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, &bindingFlags };
			set.bindingCount = static_cast<uint32_t>(std::size(bindings));
			set.pBindings = bindings;
			Check(m_vk->vkCreateDescriptorSetLayout(device, &set, nullptr, &m_setLayout), "no descriptor set layout");
			const VkDescriptorSetLayoutBinding images = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kImages, VK_SHADER_STAGE_COMPUTE_BIT };
			bindingFlags.bindingCount = 1;
			bindingFlags.pBindingFlags = &sometimes;
			set.bindingCount = 1;
			set.pBindings = &images;
			Check(m_vk->vkCreateDescriptorSetLayout(device, &set, nullptr, &m_imagesLayout), "no descriptor set layout");
			const VkDescriptorSetLayout sets[] = { m_setLayout, m_imagesLayout };
			const VkPushConstantRange push = { VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(VkDeviceAddress) };
			VkPipelineLayoutCreateInfo layout = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
			layout.setLayoutCount = 2;
			layout.pSetLayouts = sets;
			layout.pushConstantRangeCount = 1;
			layout.pPushConstantRanges = &push;
			Check(m_vk->vkCreatePipelineLayout(device, &layout, nullptr, &m_layout), "no pipeline layout");
			VkSamplerCreateInfo sampler = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
			sampler.addressModeU = sampler.addressModeV = sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
			Check(m_vk->vkCreateSampler(device, &sampler, nullptr, &m_sampler), "no sampler");
			sampler.minFilter = sampler.magFilter = VK_FILTER_LINEAR;
			sampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
			sampler.maxLod = VK_LOD_CLAMP_NONE;
			Check(m_vk->vkCreateSampler(device, &sampler, nullptr, &m_imageSamplers[1]), "no sampler");
			sampler.addressModeU = sampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
			Check(m_vk->vkCreateSampler(device, &sampler, nullptr, &m_imageSamplers[0]), "no sampler");
#define SLRAYS(step) { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, nullptr, 0, sizeof(SlRays_code##step), SlRays_code##step }
			const VkShaderModuleCreateInfo codes[] = { SLRAYS(0), SLRAYS(1), SLRAYS(2), SLRAYS(3), SLRAYS(4), SLRAYS(5), SLRAYS(6), SLRAYS(7), SLRAYS(8),
				SLRAYS(9), SLRAYS(10), SLRAYS(11), SLRAYS(12), SLRAYS(13), SLRAYS(14), SLRAYS(15) };
#undef SLRAYS
			static_assert(std::size(codes) == kSteps, "a program for each step");
			VkComputePipelineCreateInfo pipeline = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
			pipeline.stage = { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
			pipeline.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
			pipeline.stage.pName = "main";
			pipeline.layout = m_layout;
			// (at the same time: the driver takes up to two seconds for each the first time)
			VkResult results[kSteps];
			std::vector<std::thread> threads;
			for (uint32_t step = 0; step < kSteps; ++step)
			{
				threads.emplace_back([&, step, pipeline]() mutable
				{
					results[step] = m_vk->vkCreateShaderModule(device, &codes[step], nullptr, &pipeline.stage.module);
					if (results[step] == VK_SUCCESS)
					{
						results[step] = m_vk->vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &pipeline, nullptr, &m_steps[step]);
						m_vk->vkDestroyShaderModule(device, pipeline.stage.module, nullptr);
					}
				});
			}
			for (std::thread& thread : threads)
			{
				thread.join();
			}
			for (const VkResult result : results)
			{
				Check(result, "no pipeline");
			}
		}
	};

	// an acceleration structure and its memory. Built again in the same place each time (the GPU does one after the other)
	struct Structure
	{
		dxvk::Rc<Tracer> m_tracer;
		dxvk::Rc<dxvk::DxvkBuffer> m_storage;
		VkAccelerationStructureKHR m_handle = VK_NULL_HANDLE;
		VkDeviceAddress m_address = 0;
		VkDeviceSize m_scratch = 0;  // what a build of it needs

		~Structure()
		{
			if (m_handle != VK_NULL_HANDLE)
			{
				m_tracer->m_functions.m_destroy(m_tracer->m_vk->device(), m_handle, nullptr);
			}
		}

		void Create(dxvk::DxvkDevice& device, const dxvk::Rc<Tracer>& tracer, const VkAccelerationStructureBuildGeometryInfoKHR& info, uint32_t count);
	};

	dxvk::Rc<dxvk::DxvkBuffer> MakeBuffer(dxvk::DxvkDevice& device, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags memory)
	{
		dxvk::DxvkBufferCreateInfo info;
		info.size = size;
		info.usage = usage;
		info.stages = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		info.access = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
		const dxvk::Rc<dxvk::DxvkBuffer> buffer = device.createBuffer(info, memory);
		// (what is in them is known by its address)
		buffer->enableStableAddress();
		return buffer;
	}

	void Structure::Create(dxvk::DxvkDevice& device, const dxvk::Rc<Tracer>& tracer, const VkAccelerationStructureBuildGeometryInfoKHR& info, uint32_t count)
	{
		const VkDevice handle = tracer->m_vk->device();
		VkAccelerationStructureBuildSizesInfoKHR sizes = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
		tracer->m_functions.m_getSizes(handle, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sizes);
		m_tracer = tracer;
		m_scratch = Align(std::max(sizes.buildScratchSize, sizes.updateScratchSize), g_scratchAlignment);
		m_storage = MakeBuffer(device, sizes.accelerationStructureSize, kStorageUsage, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		const dxvk::DxvkResourceBufferInfo slice = m_storage->getSliceInfo();
		VkAccelerationStructureCreateInfoKHR create = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR };
		create.buffer = slice.buffer;
		create.offset = slice.offset;
		create.size = sizes.accelerationStructureSize;
		create.type = info.type;
		Tracer::Check(tracer->m_functions.m_create(handle, &create, nullptr, &m_handle), "no acceleration structure");
		VkAccelerationStructureDeviceAddressInfoKHR address = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR };
		address.accelerationStructure = m_handle;
		m_address = tracer->m_functions.m_getAddress(handle, &address);
	}
}

class SlRayMesh : public dxvk::RcObject
{
public:
	// (together: they are read for every instance of every picture)
	VkDeviceAddress m_indicesAddress = 0;
	VkDeviceAddress m_lookAddress = 0;      // 0 without
	uint32_t m_indexSize = 0;
	float m_texCoordsPerUnit = 0.0f;
	bool m_built = false;
	uint64_t m_picture = 0;                 // the last view it was in
	Structure m_structure;
	dxvk::Rc<dxvk::DxvkBuffer> m_vertices;  // until it is built, when they don't move
	dxvk::Rc<dxvk::DxvkBuffer> m_indices;
	dxvk::Rc<dxvk::DxvkBuffer> m_look;      // SlRayVertex
	VkAccelerationStructureGeometryKHR m_geometry = { };
	VkDeviceSize m_offset = 0;
	uint32_t m_triangles = 0;
	bool m_moves = false;
	uint32_t m_refits = 0;                  // to go until a whole build, when they move

	// refit: the one it has fitted to where the vertices are now, in about a third of the time, but it slowly gets worse
	VkAccelerationStructureBuildGeometryInfoKHR GetBuild(bool refit = false) const
	{
		VkAccelerationStructureBuildGeometryInfoKHR info = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
		info.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
		info.flags = m_moves ? VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR | VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR : VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		info.mode = refit ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
		info.srcAccelerationStructure = refit ? m_structure.m_handle : VK_NULL_HANDLE;
		info.geometryCount = 1;
		info.pGeometries = &m_geometry;
		return info;
	}
};

namespace
{
	// all the meshes' instances, as large as the most there were
	struct Scene : public dxvk::RcObject
	{
		Structure m_structure;
		uint32_t m_capacity = 0;
	};

	VkAccelerationStructureGeometryKHR GetInstanceGeometry(VkDeviceAddress instances)
	{
		VkAccelerationStructureGeometryKHR geometry = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
		geometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
		geometry.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
		geometry.geometry.instances.data.deviceAddress = instances;
		return geometry;
	}

	VkAccelerationStructureBuildGeometryInfoKHR GetSceneBuild(const VkAccelerationStructureGeometryKHR& geometry)
	{
		VkAccelerationStructureBuildGeometryInfoKHR info = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
		info.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
		info.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
		info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
		info.geometryCount = 1;
		info.pGeometries = &geometry;
		return info;
	}

	// where the textures found for a picture are among its images
	struct Found
	{
		enum { kSize = 8192 };                  // (kImages is far fewer)
		struct Entry
		{
			uintptr_t m_key = 0;                // 0: free
			uint32_t m_image = kNoImage;
		};
		std::vector<Entry> m_entries = std::vector<Entry>(kSize);
		Entry m_last;
		uint32_t m_used = 0;

		// the key's, or the free one to fill in
		Entry& Get(uintptr_t key)
		{
			size_t at = (key * 0x9E3779B97F4A7C15ull) >> 51;
			while (m_entries[at].m_key != key && m_entries[at].m_key != 0)
			{
				at = (at + 1) % kSize;
			}
			if (m_entries[at].m_key == 0 && ++m_used >= kSize - 1)
			{
				m_last = Entry();  // (never so many: the rest go without)
				return m_last;
			}
			return m_entries[at];
		}
	};

	// one picture's work, kept until the GPU has done it
	struct Work : public dxvk::RcObject
	{
		struct Build
		{
			dxvk::Rc<SlRayMesh> m_mesh;
			dxvk::Rc<dxvk::DxvkBuffer> m_vertices;  // the game's, for the ones that moved
			bool m_refit;
		};

		dxvk::Rc<Tracer> m_tracer;
		uint32_t m_firstTime = kTime_Meshes;    // the parts it does
		uint32_t m_endTime = kTime_Occlusion;
		dxvk::Rc<Work> m_view;                  // for the occlusion and the reflections: the view's work, whose scene they go through
		FrameConstants m_constants = { };
		std::vector<dxvk::Rc<SlRayMesh>> m_meshes;
		std::vector<Build> m_builds;
		dxvk::Rc<Scene> m_scene;
		dxvk::Rc<dxvk::DxvkBuffer> m_scratch;
		dxvk::Rc<dxvk::DxvkBuffer> m_data;         // FrameConstants, then the instances
		dxvk::Rc<dxvk::DxvkBuffer> m_pixels;       // for the shadows: the distances, then the lights; then for what shines
		uint32_t m_instanceCount = 0;
		uint32_t m_step = 0;                       // with m_view
		uint32_t m_width = 0;                      // of what is drawn
		uint32_t m_height = 0;
		struct Image
		{
			dxvk::Rc<dxvk::DxvkImageView> m_view;
			bool m_clamped;
		};
		std::vector<Image> m_images;
		dxvk::Rc<dxvk::DxvkImage> m_depth;
		dxvk::Rc<dxvk::DxvkImage> m_mask;          // what is drawn; null: only the scene is made
		dxvk::Rc<dxvk::DxvkImage> m_normals;       // for the occlusion; for the reflections the rays
		dxvk::Rc<dxvk::DxvkImage> m_colour;        // for the reflections
		std::vector<Image> m_volumes;
		std::vector<SlRayLamp> m_lamps;
		dxvk::Rc<dxvk::DxvkBuffer> m_probes;       // the view's, for the bounced light and what is drawn after it
		std::vector<SlRayProbe> m_updates;         // those to trace first
		bool m_emptyProbes = false;
		VkImageView m_views[4] = { };
		VkDescriptorPool m_pool = VK_NULL_HANDLE;
		VkDescriptorSet m_imagesSet = VK_NULL_HANDLE;  // the view's
		VkDescriptorPool m_imagesPool = VK_NULL_HANDLE;
		VkQueryPool m_queries = VK_NULL_HANDLE;     // the times each part begins, and the end

		~Work()
		{
			const dxvk::Rc<dxvk::vk::DeviceFn>& vk = m_tracer->m_vk;
			uint64_t at[kTimes + 1];
			const uint32_t first = m_firstTime;
			const uint32_t end = m_endTime;
			if (m_queries != VK_NULL_HANDLE && vk->vkGetQueryPoolResults(vk->device(), m_queries, first, end + 1 - first, sizeof(at), at + first, sizeof(at[0]), VK_QUERY_RESULT_64_BIT) == VK_SUCCESS)
			{
				const std::lock_guard<std::mutex> lock(g_timesMutex);
				for (uint32_t i = first; i < end; ++i)
				{
					g_times[i] += static_cast<double>(at[i + 1] - at[i]) * g_timestampPeriod * 1e-6;
					++g_timedPictures[i];
				}
			}
			vk->vkDestroyQueryPool(vk->device(), m_queries, nullptr);
			vk->vkDestroyDescriptorPool(vk->device(), m_pool, nullptr);
			vk->vkDestroyDescriptorPool(vk->device(), m_imagesPool, nullptr);
			for (VkImageView view : m_views)
			{
				vk->vkDestroyImageView(vk->device(), view, nullptr);
			}
		}

		void MakeView(uint32_t index, const dxvk::DxvkImage& image, VkImageUsageFlags usage, VkImageAspectFlags aspect)
		{
			VkImageViewUsageCreateInfo viewUsage = { VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO };
			viewUsage.usage = usage;
			VkImageViewCreateInfo view = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, &viewUsage };
			view.image = image.handle();
			view.viewType = VK_IMAGE_VIEW_TYPE_2D;
			view.format = image.info().format;
			view.subresourceRange = { aspect, 0, 1, 0, 1 };
			Tracer::Check(m_tracer->m_vk->vkCreateImageView(m_tracer->m_vk->device(), &view, nullptr, &m_views[index]), "no image view");
		}

		std::vector<VkDescriptorImageInfo> GetImages(const std::vector<Image>& from) const
		{
			std::vector<VkDescriptorImageInfo> images;
			images.reserve(from.size());
			for (const Image& image : from)
			{
				images.push_back({ m_tracer->m_imageSamplers[image.m_clamped ? 1 : 0], image.m_view->handle(), image.m_view->image()->info().layout });
			}
			return images;
		}

		VkDescriptorSet MakeImagesSet()
		{
			if (m_imagesSet == VK_NULL_HANDLE)
			{
				const dxvk::Rc<dxvk::vk::DeviceFn>& vk = m_tracer->m_vk;
				const VkDescriptorPoolSize size = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kImages };
				VkDescriptorPoolCreateInfo pool = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
				pool.maxSets = 1;
				pool.poolSizeCount = 1;
				pool.pPoolSizes = &size;
				Tracer::Check(vk->vkCreateDescriptorPool(vk->device(), &pool, nullptr, &m_imagesPool), "no descriptor pool");
				VkDescriptorSetAllocateInfo allocate = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
				allocate.descriptorPool = m_imagesPool;
				allocate.descriptorSetCount = 1;
				allocate.pSetLayouts = &m_tracer->m_imagesLayout;
				Tracer::Check(vk->vkAllocateDescriptorSets(vk->device(), &allocate, &m_imagesSet), "no descriptor set");
				const std::vector<VkDescriptorImageInfo> images = GetImages(m_images);
				VkWriteDescriptorSet write = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
				write.dstSet = m_imagesSet;
				write.descriptorCount = static_cast<uint32_t>(images.size());
				write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				write.pImageInfo = images.data();
				vk->vkUpdateDescriptorSets(vk->device(), images.empty() ? 0 : 1, &write, 0, nullptr);
			}
			return m_imagesSet;
		}

		VkDescriptorSet MakeSet()
		{
			const dxvk::Rc<dxvk::vk::DeviceFn>& vk = m_tracer->m_vk;
			const VkDescriptorPoolSize sizes[] = { { VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1 }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 }, { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1 },
				{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2 + kVolumes } };
			VkDescriptorPoolCreateInfo pool = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
			pool.maxSets = 1;
			pool.poolSizeCount = static_cast<uint32_t>(std::size(sizes));
			pool.pPoolSizes = sizes;
			Tracer::Check(vk->vkCreateDescriptorPool(vk->device(), &pool, nullptr, &m_pool), "no descriptor pool");
			VkDescriptorSetAllocateInfo allocate = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
			allocate.descriptorPool = m_pool;
			allocate.descriptorSetCount = 1;
			allocate.pSetLayouts = &m_tracer->m_setLayout;
			VkDescriptorSet set = VK_NULL_HANDLE;
			Tracer::Check(vk->vkAllocateDescriptorSets(vk->device(), &allocate, &set), "no descriptor set");
			VkWriteDescriptorSetAccelerationStructureKHR scene = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR };
			scene.accelerationStructureCount = 1;
			scene.pAccelerationStructures = &m_scene->m_structure.m_handle;
			const VkDescriptorImageInfo depth = { m_tracer->m_sampler, m_views[0], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			const VkDescriptorImageInfo mask = { VK_NULL_HANDLE, m_views[1], VK_IMAGE_LAYOUT_GENERAL };
			const std::vector<VkDescriptorImageInfo> volumes = GetImages(m_volumes);
			const VkDescriptorImageInfo normals = { m_tracer->m_sampler, m_views[2], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			const VkDescriptorImageInfo colour = { m_tracer->m_imageSamplers[1], m_views[3], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
			std::vector<VkWriteDescriptorSet> writes;
			const auto write = [&](uint32_t binding, VkDescriptorType type, const VkDescriptorImageInfo* infos, size_t count)
			{
				if (count != 0)
				{
					VkWriteDescriptorSet written = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, type == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR ? &scene : nullptr };
					written.dstSet = set;
					written.dstBinding = binding;
					written.descriptorCount = static_cast<uint32_t>(count);
					written.descriptorType = type;
					written.pImageInfo = infos;
					writes.push_back(written);
				}
			};
			write(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, nullptr, 1);
			write(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &depth, 1);
			write(2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &mask, 1);
			write(3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &normals, m_normals != nullptr ? 1 : 0);
			write(4, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &colour, m_colour != nullptr ? 1 : 0);
			write(5, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, volumes.data(), volumes.size());
			vk->vkUpdateDescriptorSets(vk->device(), static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
			return set;
		}
	};

	// what the calling thread keeps from picture to picture (never freed: the device may be gone before the program's end)
	struct State
	{
		dxvk::Rc<Tracer> m_tracer;
		dxvk::Rc<Scene> m_scene;
		dxvk::Rc<dxvk::DxvkBuffer> m_scratch;
		dxvk::Rc<dxvk::DxvkBuffer> m_pixels;
		dxvk::Rc<dxvk::DxvkBuffer> m_probes[SlRayBounced::kViews];
		dxvk::Rc<Work> m_view;                  // the last
		uint32_t m_firstRefits = 0;
		uint64_t m_picture = 0;                 // counts the views
	};
	State& GetState()
	{
		static State* const s_state = new State;
		return *s_state;
	}

	void GiveUp(const char* why)
	{
		dxvk::Logger::err(dxvk::str::format("SlRayTracing: given up: ", why));
		g_usable = false;
	}

	const dxvk::Rc<Tracer>& GetTracer(dxvk::DxvkDevice& device)
	{
		State& state = GetState();
		if (state.m_tracer == nullptr || state.m_tracer->m_vk != device.vkd())
		{
			const dxvk::Rc<Tracer> tracer = new Tracer(device.vkd());
			// (the first time this may take a few seconds, until the driver knows them: until then the game lights the scene its own way)
			std::thread([tracer]()
			{
				try
				{
					tracer->MakePipeline();
					tracer->m_ready = true;
				}
				catch (const dxvk::DxvkError& error)
				{
					dxvk::Logger::err(dxvk::str::format("SlRayTracing: ", error.message()));
					tracer->m_failed = true;
				}
			}).detach();
			state.m_tracer = tracer;
			state.m_scene = nullptr;
			state.m_scratch = nullptr;
			state.m_pixels = nullptr;
			for (dxvk::Rc<dxvk::DxvkBuffer>& probes : state.m_probes)
			{
				probes = nullptr;
			}
			state.m_view = nullptr;
		}
		return state.m_tracer;
	}

	void Barrier(const dxvk::vk::DeviceFn& vk, VkCommandBuffer commands, VkPipelineStageFlags2 from, VkAccessFlags2 written, VkPipelineStageFlags2 to, VkAccessFlags2 access)
	{
		VkMemoryBarrier2 memory = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 };
		memory.srcStageMask = from;
		memory.srcAccessMask = written;
		memory.dstStageMask = to;
		memory.dstAccessMask = access;
		VkDependencyInfo dependency = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
		dependency.memoryBarrierCount = 1;
		dependency.pMemoryBarriers = &memory;
		vk.vkCmdPipelineBarrier2(commands, &dependency);
	}
}

namespace dxvk
{
	// (a friend of D3D9DeviceEx and DxvkCommandList: tools\setup.ps1, Update-DxvkSource)
	struct SlRayTracingAccess
	{
		// how a texture is read, null when it can't be
		static Rc<DxvkImageView> GetView(D3D9DeviceEx* device, IDirect3DBaseTexture9* from, bool srgb)
		{
			D3D9CommonTexture* const texture = from != 0 ? GetCommonTexture(from) : 0;
			if (texture == 0 || texture->GetImage() == nullptr)
			{
				return nullptr;
			}
			// (the game's textures are only given to the GPU when something is first drawn with them)
			if (texture->IsManaged() && texture->NeedsAnyUpload())
			{
				device->UploadManagedTexture(texture);
			}
			return texture->GetSampleView(srgb);
		}

		// a texture among the picture's
		static uint32_t FindImage(D3D9DeviceEx* device, Work& work, Found& found, IDirect3DTexture9* texture, bool clamped, bool srgb)
		{
			if (texture == 0)
			{
				return kNoImage;
			}
			const uintptr_t key = reinterpret_cast<uintptr_t>(texture) | (clamped ? 1 : 0) | (srgb ? 2 : 0);
			Found::Entry& entry = found.Get(key);
			if (entry.m_key == key)
			{
				return entry.m_image;
			}
			const Rc<DxvkImageView> view = work.m_images.size() < kImages ? GetView(device, texture, srgb) : nullptr;
			const uint32_t image = view != nullptr ? static_cast<uint32_t>(work.m_images.size()) : kNoImage;
			if (view != nullptr)
			{
				work.m_images.push_back({ view, clamped });
			}
			entry.m_key = key;
			entry.m_image = image;
			return image;
		}

		// on the command thread
		static void Record(DxvkContext* ctx, const Rc<Work>& work)
		{
			DxvkImageUsageInfo usage = {};
			usage.usage = VK_IMAGE_USAGE_STORAGE_BIT;
			usage.stages = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
			usage.access = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
			VkDescriptorSet set = VK_NULL_HANDLE;
			if (work->m_mask != nullptr)
			{
				if (!ctx->ensureImageCompatibility(work->m_mask, usage))
				{
					throw DxvkError("the mask can't be written");
				}
				work->MakeView(0, *work->m_depth, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
				work->MakeView(1, *work->m_mask, VK_IMAGE_USAGE_STORAGE_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
				if (work->m_normals != nullptr)
				{
					work->MakeView(2, *work->m_normals, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
				}
				if (work->m_colour != nullptr)
				{
					work->MakeView(3, *work->m_colour, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
				}
				set = work->MakeSet();
			}
			VkQueryPoolCreateInfo queries = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO };
			queries.queryType = VK_QUERY_TYPE_TIMESTAMP;
			queries.queryCount = kTimes + 1;
			if (g_timed)
			{
				Tracer::Check(work->m_tracer->m_vk->vkCreateQueryPool(work->m_tracer->m_vk->device(), &queries, nullptr, &work->m_queries), "no query pool");
				work->m_tracer->m_vk->vkResetQueryPool(work->m_tracer->m_vk->device(), work->m_queries, 0, kTimes + 1);
			}
			const Tracer& tracer = *work->m_tracer;
			const vk::DeviceFn& vk = *tracer.m_vk;

			if (work->m_mask != nullptr)
			{
				ctx->releaseExternalResource(work->m_depth, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
				ctx->releaseExternalResource(work->m_mask, VK_IMAGE_LAYOUT_GENERAL);
			}
			if (work->m_normals != nullptr)
			{
				ctx->releaseExternalResource(work->m_normals, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			}
			if (work->m_colour != nullptr)
			{
				ctx->releaseExternalResource(work->m_colour, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			}
			const Rc<DxvkCommandList> list = ctx->beginExternalRendering();
			const VkCommandBuffer commands = list->getCmdBuffer(DxvkCmdBuffer::ExecBuffer);
			const auto timestamp = [&](uint32_t part)
			{
				if (work->m_queries != VK_NULL_HANDLE)
				{
					vk.vkCmdWriteTimestamp2(commands, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, work->m_queries, part);
				}
			};
			const VkPipelineStageFlags2 building = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
			const VkAccessFlags2 reading = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
			const VkAccessFlags2 writing = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;

			Barrier(vk, commands, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, building | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
				reading | writing | VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT);
			Work& view = work->m_view != nullptr ? *work->m_view : *work;
			for (const std::vector<Work::Image>* const images : { &view.m_images, &work->m_volumes })
			{
				for (const Work::Image& image : *images)
				{
					list->track(Rc<DxvkImage>(image.m_view->image()), DxvkAccess::Read);
				}
			}
			const VkDeviceAddress data = work->m_data->getSliceInfo().gpuAddress;
			if (work->m_view == nullptr)
			{
				timestamp(kTime_Meshes);
				const VkDeviceAddress scratch = Align(work->m_scratch->getSliceInfo().gpuAddress, g_scratchAlignment);
				if (!work->m_builds.empty())
				{
					const size_t count = work->m_builds.size();
					std::vector<VkAccelerationStructureBuildGeometryInfoKHR> infos(count);
					std::vector<VkAccelerationStructureBuildRangeInfoKHR> ranges(count);
					std::vector<const VkAccelerationStructureBuildRangeInfoKHR*> rangePointers(count);
					std::vector<VkAccelerationStructureGeometryKHR> geometries(count);
					VkDeviceSize offset = 0;
					for (size_t i = 0; i < count; ++i)
					{
						const Work::Build& build = work->m_builds[i];
						const SlRayMesh& mesh = *build.m_mesh;
						geometries[i] = mesh.m_geometry;
						if (build.m_vertices != nullptr)
						{
							// (known only here: the game's lock may have given the buffer other memory)
							geometries[i].geometry.triangles.vertexData.deviceAddress = build.m_vertices->getSliceInfo().gpuAddress + mesh.m_offset;
							list->track(build.m_vertices, DxvkAccess::Read);
						}
						infos[i] = mesh.GetBuild(build.m_refit);
						infos[i].pGeometries = &geometries[i];
						infos[i].dstAccelerationStructure = mesh.m_structure.m_handle;
						infos[i].scratchData.deviceAddress = scratch + offset;
						offset += mesh.m_structure.m_scratch;
						ranges[i] = { mesh.m_triangles, 0, 0, 0 };
						rangePointers[i] = &ranges[i];
					}
					tracer.m_functions.m_build(commands, static_cast<uint32_t>(count), infos.data(), rangePointers.data());
					Barrier(vk, commands, building, writing, building, reading | writing);
				}
				timestamp(kTime_Scene);
				const VkAccelerationStructureGeometryKHR geometry = GetInstanceGeometry(data + kInstancesOffset);
				VkAccelerationStructureBuildGeometryInfoKHR info = GetSceneBuild(geometry);
				info.dstAccelerationStructure = work->m_scene->m_structure.m_handle;
				info.scratchData.deviceAddress = scratch;
				const VkAccelerationStructureBuildRangeInfoKHR range = { work->m_instanceCount, 0, 0, 0 };
				const VkAccelerationStructureBuildRangeInfoKHR* const rangePointer = &range;
				tracer.m_functions.m_build(commands, 1, &info, &rangePointer);
				Barrier(vk, commands, building, writing, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, reading);
			}
			timestamp(work->m_view == nullptr ? kTime_Rays : work->m_firstTime);
			if (set != VK_NULL_HANDLE)
			{
				const VkDescriptorSet sets[] = { set, view.MakeImagesSet() };
				vk.vkCmdBindDescriptorSets(commands, VK_PIPELINE_BIND_POINT_COMPUTE, tracer.m_layout, 0, 2, sets, 0, nullptr);
				vk.vkCmdPushConstants(commands, tracer.m_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(data), &data);
			}
			const auto draw = [&](uint32_t step, uint32_t apart = 1)
			{
				vk.vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_COMPUTE, tracer.m_steps[step]);
				vk.vkCmdDispatch(commands, (work->m_width + 8 * apart - 1) / (8 * apart), (work->m_height + 8 * apart - 1) / (8 * apart), 1);
			};
			if (work->m_view != nullptr)
			{
				const VkPipelineStageFlags2 computing = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
				if (work->m_emptyProbes)
				{
					const DxvkResourceBufferInfo probes = work->m_probes->getSliceInfo();
					vk.vkCmdFillBuffer(commands, probes.buffer, probes.offset, probes.size, 0);
					Barrier(vk, commands, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, computing, VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT);
				}
				if (!work->m_updates.empty())
				{
					vk.vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_COMPUTE, tracer.m_steps[kStep_Probes]);
					vk.vkCmdDispatch(commands, static_cast<uint32_t>(work->m_updates.size()), 1, 1);
					Barrier(vk, commands, computing, VK_ACCESS_2_SHADER_WRITE_BIT, computing, VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT);
				}
				if (work->m_step == kStep_Bounced)
				{
					vk.vkCmdBindPipeline(commands, VK_PIPELINE_BIND_POINT_COMPUTE, tracer.m_steps[kStep_Settle]);
					vk.vkCmdDispatch(commands, SlRayBounced::kLevels * SlRayBounced::kProbes / 64, 1, 1);
					Barrier(vk, commands, computing, VK_ACCESS_2_SHADER_WRITE_BIT, computing, VK_ACCESS_2_SHADER_READ_BIT);
					if (work->m_constants.m_quality == 1)
					{
						draw(kStep_BouncedSome, 2);
						Barrier(vk, commands, computing, VK_ACCESS_2_SHADER_WRITE_BIT, computing, VK_ACCESS_2_SHADER_READ_BIT);
					}
				}
				draw(work->m_step);
				if (work->m_step == kStep_Reflections || work->m_step == kStep_Shine || work->m_step == kStep_Lamps || work->m_step == kStep_Water)
				{
					Barrier(vk, commands, computing, VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT, computing, VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT);
					draw(work->m_step + 1);
				}
				timestamp(work->m_endTime);
			}
			else
			{
				const VkPipelineStageFlags2 computing = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
				if (work->m_mask != nullptr)
				{
					draw(kStep_Distance);
				}
				timestamp(kTime_Soft);
				if (work->m_mask != nullptr && work->m_constants.m_softness != 0.0f)
				{
					Barrier(vk, commands, computing, VK_ACCESS_2_SHADER_WRITE_BIT, computing, VK_ACCESS_2_SHADER_READ_BIT);
					draw(kStep_Blur);
					Barrier(vk, commands, computing, VK_ACCESS_2_SHADER_WRITE_BIT, computing, VK_ACCESS_2_SHADER_READ_BIT);
					draw(kStep_Smooth);
				}
				timestamp(kTime_Occlusion);
			}

			list->track(work);
			list->m_cmd.execCommands = true;
			// (a descriptor set of its own was bound)
			list->invalidateDescriptorHeapBinding();
			if (work->m_mask != nullptr)
			{
				ctx->acquireExternalResource(work->m_depth, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
				ctx->acquireExternalResource(work->m_mask, VK_IMAGE_LAYOUT_GENERAL);
			}
			if (work->m_normals != nullptr)
			{
				ctx->acquireExternalResource(work->m_normals, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			}
			if (work->m_colour != nullptr)
			{
				ctx->acquireExternalResource(work->m_colour, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			}
		}

		static void Emit(D3D9DeviceEx* device, const Rc<Work>& work)
		{
			device->EmitCs([cWork = work](DxvkContext* ctx)
			{
				try
				{
					Record(ctx, cWork);
				}
				catch (const DxvkError& error)
				{
					Logger::err(str::format("SlRayTracing: ", error.message()));
					cWork->m_tracer->m_failed = true;
				}
			});
		}
	};
}

void SlRayTracing_Choose(bool wanted)
{
	g_wanted = wanted;
}

bool SlRayTracing_IsChosen()
{
	return g_wanted;
}

bool SlRayTracing_IsAvailable()
{
	return g_usable;
}

void SlRayTracing_TakeTimes(double times[10])
{
	const std::lock_guard<std::mutex> lock(g_timesMutex);
	g_timed = true;
	for (uint32_t i = 0; i < kTimes; ++i)
	{
		times[i] = g_timedPictures[i] != 0 ? g_times[i] / g_timedPictures[i] : 0.0;
		g_times[i] = 0.0;
		g_timedPictures[i] = 0;
	}
}

VkBufferUsageFlags SlRayTracing_GetBufferUsage()
{
	return g_usable ? kInputUsage | kStorageUsage : 0;
}

VkResult SlRayTracing_CreateDevice(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, const VkDeviceCreateInfo& info, VkDevice* device)
{
	g_usable = false;
	if (g_wanted)
	{
		uint32_t count = 0;
		vk.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
		std::vector<VkExtensionProperties> properties(count);
		vk.vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, properties.data());
		std::vector<const char*> extensions(info.ppEnabledExtensionNames, info.ppEnabledExtensionNames + info.enabledExtensionCount);
		bool supported = true;
		for (const char* const name : kExtensions)
		{
			supported = supported && std::any_of(properties.begin(), properties.end(), [name](const VkExtensionProperties& p) { return std::strcmp(p.extensionName, name) == 0; });
			extensions.push_back(name);
		}
		VkPhysicalDeviceRayQueryFeaturesKHR rayQuery = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };
		VkPhysicalDeviceAccelerationStructureFeaturesKHR structures = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rayQuery };
		if (supported)
		{
			VkPhysicalDeviceFeatures2 features = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &structures };
			vk.vkGetPhysicalDeviceFeatures2(physical, &features);
			VkPhysicalDeviceAccelerationStructurePropertiesKHR limits = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR };
			VkPhysicalDeviceProperties2 card = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &limits };
			vk.vkGetPhysicalDeviceProperties2(physical, &card);
			g_timestampPeriod = card.properties.limits.timestampPeriod;
			g_scratchAlignment = std::max<VkDeviceSize>(limits.minAccelerationStructureScratchOffsetAlignment, 1);
		}
		bool imageArrays = false;  // (as DXVK turns them on)
		for (const VkBaseInStructure* next = static_cast<const VkBaseInStructure*>(info.pNext); next != nullptr; next = next->pNext)
		{
			if (next->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES)
			{
				imageArrays = reinterpret_cast<const VkPhysicalDeviceVulkan12Features*>(next)->shaderSampledImageArrayNonUniformIndexing;
			}
		}
		if (supported && imageArrays && rayQuery.rayQuery && structures.accelerationStructure)
		{
			rayQuery = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR, const_cast<void*>(info.pNext), VK_TRUE };
			structures = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rayQuery, VK_TRUE };
			VkDeviceCreateInfo added = info;
			added.pNext = &structures;
			added.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
			added.ppEnabledExtensionNames = extensions.data();
			if (vk.vkCreateDevice(physical, &added, nullptr, device) == VK_SUCCESS)
			{
				dxvk::Logger::info("SlRayTracing: on");
				g_usable = true;
				return VK_SUCCESS;
			}
		}
		dxvk::Logger::warn("SlRayTracing: not on this graphics card or driver");
	}
	return vk.vkCreateDevice(physical, &info, nullptr, device);
}

SlRayMesh* SlRayTracing_CreateMesh(IDirect3DDevice9* direct3D, const SlRayMeshSource& source)
{
	if (!g_usable)
	{
		return 0;
	}
	dxvk::D3D9DeviceEx* const d3d9 = static_cast<dxvk::D3D9DeviceEx*>(direct3D);
	try
	{
		const dxvk::Rc<dxvk::DxvkDevice> device = d3d9->GetDXVKDevice();
		const dxvk::Rc<Tracer> tracer = GetTracer(*device);
		const dxvk::Rc<SlRayMesh> mesh = new SlRayMesh;
		mesh->m_triangles = source.m_indexCount / 3;
		mesh->m_moves = source.m_pPositions == 0;
		mesh->m_offset = source.m_offset;
		const size_t indexBytes = size_t(source.m_indexCount) * source.m_indexSize;
		mesh->m_indexSize = source.m_indexSize;
		mesh->m_texCoordsPerUnit = source.m_texCoordsPerUnit;
		mesh->m_indices = MakeBuffer(*device, Align(indexBytes, 4), kInputUsage, kUploadMemory);
		memcpy(mesh->m_indices->mapPtr(0), source.m_pIndices, indexBytes);
		VkAccelerationStructureGeometryKHR& geometry = mesh->m_geometry;
		geometry = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
		geometry.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
		if (source.m_pLook != 0)
		{
			mesh->m_look = MakeBuffer(*device, source.m_vertexCount * sizeof(SlRayVertex), kInputUsage, kUploadMemory);
			memcpy(mesh->m_look->mapPtr(0), source.m_pLook, source.m_vertexCount * sizeof(SlRayVertex));
			mesh->m_lookAddress = mesh->m_look->getSliceInfo().gpuAddress;
		}
		VkAccelerationStructureGeometryTrianglesDataKHR& triangles = geometry.geometry.triangles;
		triangles = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR };
		triangles.vertexFormat = source.m_format == kSlRayPosition_Float3 ? VK_FORMAT_R32G32B32_SFLOAT : VK_FORMAT_R16G16B16A16_SFLOAT;
		triangles.vertexStride = source.m_stride;
		triangles.maxVertex = source.m_vertexCount - 1;
		triangles.indexType = source.m_indexSize == 2 ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32;
		mesh->m_indicesAddress = mesh->m_indices->getSliceInfo().gpuAddress;
		triangles.indexData.deviceAddress = mesh->m_indicesAddress;
		if (!mesh->m_moves)
		{
			// (only the positions of the vertices)
			const size_t size = source.m_format == kSlRayPosition_Float3 ? 12 : 8;
			mesh->m_vertices = MakeBuffer(*device, source.m_vertexCount * size, kInputUsage, kUploadMemory);
			char* to = static_cast<char*>(mesh->m_vertices->mapPtr(0));
			const char* from = static_cast<const char*>(source.m_pPositions);
			for (unsigned int i = 0; i < source.m_vertexCount; ++i, to += size, from += source.m_stride)
			{
				memcpy(to, from, size);
			}
			triangles.vertexStride = size;
			triangles.vertexData.deviceAddress = mesh->m_vertices->getSliceInfo().gpuAddress;
		}
		mesh->m_structure.Create(*device, tracer, mesh->GetBuild(), mesh->m_triangles);
		++g_SlRayTracing_stats.m_meshes;
		g_SlRayTracing_stats.m_triangles += mesh->m_triangles;
		g_SlRayTracing_stats.m_kilobytes += static_cast<unsigned int>(mesh->m_structure.m_storage->info().size >> 10);
		mesh->incRef();
		return mesh.ptr();
	}
	catch (const dxvk::DxvkError& error)
	{
		GiveUp(error.message().c_str());
		return 0;
	}
}

void SlRayTracing_ReleaseMesh(SlRayMesh*& mesh)
{
	if (mesh != 0)
	{
		SlRayMesh* const released = mesh;
		mesh = 0;
		--g_SlRayTracing_stats.m_meshes;
		g_SlRayTracing_stats.m_triangles -= released->m_triangles;
		g_SlRayTracing_stats.m_kilobytes -= static_cast<unsigned int>(released->m_structure.m_storage->info().size >> 10);
		if (released->decRef() == 0)
		{
			delete released;
		}
	}
}

bool SlRayTracing_DrawView(IDirect3DDevice9* direct3D, const SlRayView& view)
{
	State& state = GetState();
	if (!g_usable || view.m_instanceCount == 0)
	{
		return false;
	}
	dxvk::D3D9CommonTexture* const depth = dxvk::GetCommonTexture(view.m_pDepth);
	dxvk::D3D9CommonTexture* const normals = dxvk::GetCommonTexture(view.m_pNormals);
	dxvk::D3D9CommonTexture* const mask = view.m_pMask != 0 ? dxvk::GetCommonTexture(view.m_pMask) : 0;
	if (depth == 0 || normals == 0 || normals->GetImage() == nullptr || depth->GetImage() == nullptr || (mask != 0 && mask->GetImage() == nullptr))
	{
		return false;
	}
	dxvk::D3D9DeviceEx* const d3d9 = static_cast<dxvk::D3D9DeviceEx*>(direct3D);
	const dxvk::D3D9DeviceLock lock = d3d9->LockDevice();
	try
	{
		const dxvk::Rc<dxvk::DxvkDevice> device = d3d9->GetDXVKDevice();
		const dxvk::Rc<Tracer> tracer = GetTracer(*device);
		if (tracer->m_failed)  // (found out on the command thread, about a frame ago)
		{
			GiveUp("a picture failed");
			return false;
		}
		if (!tracer->m_ready)
		{
			return false;
		}
		const dxvk::Rc<Work> work = new Work;
		work->m_tracer = tracer;
		work->m_depth = depth->GetImage();
		if (mask != 0)
		{
			work->m_mask = mask->GetImage();
			work->m_normals = normals->GetImage();
		}
		work->m_width = view.m_width;
		work->m_height = view.m_height;
		work->m_instanceCount = view.m_instanceCount;

		VkDeviceSize scratch = 0;
		for (unsigned int i = 0; i < view.m_moveCount; ++i)
		{
			SlRayMesh* const mesh = view.m_pMoves[i].m_pMesh;
			dxvk::D3D9CommonBuffer* const vertices = static_cast<dxvk::D3D9VertexBuffer*>(view.m_pMoves[i].m_pVertices)->GetCommonBuffer();
			work->m_builds.push_back({ mesh, vertices->GetBuffer<dxvk::D3D9_COMMON_BUFFER_TYPE_REAL>(), mesh->m_refits != 0 });
			// (whole builds of the meshes made together in different pictures)
			mesh->m_refits = mesh->m_refits != 0 ? mesh->m_refits - 1 : (mesh->m_built ? kRefits : ++state.m_firstRefits % kRefits);
			mesh->m_built = true;
			scratch += mesh->m_structure.m_scratch;
		}
		const VkDeviceSize surfacesOffset = kInstancesOffset + view.m_instanceCount * sizeof(VkAccelerationStructureInstanceKHR);
		work->m_data = MakeBuffer(*device, surfacesOffset + view.m_instanceCount * sizeof(Surface), kInputUsage, kUploadMemory);
		Surface* const surfaces = static_cast<Surface*>(work->m_data->mapPtr(surfacesOffset));
		Found images;
		++state.m_picture;
		VkAccelerationStructureInstanceKHR* instances = static_cast<VkAccelerationStructureInstanceKHR*>(work->m_data->mapPtr(kInstancesOffset));
		for (unsigned int i = 0; i < view.m_instanceCount; ++i, ++instances)
		{
			const SlRayInstance& instance = view.m_pInstances[i];
			SlRayMesh* const mesh = instance.m_pMesh;
			if (!mesh->m_built)
			{
				mesh->m_built = true;
				work->m_builds.push_back({ mesh, nullptr, false });
				scratch += mesh->m_structure.m_scratch;
			}
			if (mesh->m_picture != state.m_picture)
			{
				mesh->m_picture = state.m_picture;
				work->m_meshes.push_back(mesh);
			}
			VkAccelerationStructureInstanceKHR written = { };
			memcpy(&written.transform, instance.m_transform, sizeof(written.transform));
			// (nothing is known of how it looks)
			written.mask = mesh->m_lookAddress != 0 ? instance.m_kinds : instance.m_kinds & ~(kSlRayKind_Mirror | kSlRayKind_Still);
			written.flags = (instance.m_mirrored ? VK_GEOMETRY_INSTANCE_TRIANGLE_FLIP_FACING_BIT_KHR : 0) |
				(instance.m_twoSided ? VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR : 0);
			Surface surface = { };
			surface.m_holes = kNoImage;
			surface.m_paint = kNoImage;
			if (mesh->m_lookAddress != 0)
			{
				surface.m_vertices = mesh->m_lookAddress;
				surface.m_indices = mesh->m_indicesAddress;
				memcpy(surface.m_texTransform, instance.m_texTransform, sizeof(surface.m_texTransform));
				surface.m_threshold = instance.m_threshold;
				surface.m_holes = dxvk::SlRayTracingAccess::FindImage(d3d9, *work, images, instance.m_pTexture, instance.m_clamped, false);
				surface.m_indexSize = mesh->m_indexSize;
				surface.m_image = dxvk::SlRayTracingAccess::FindImage(d3d9, *work, images, instance.m_pColour, instance.m_colourClamped, instance.m_colourSrgb);
				memcpy(surface.m_colour, instance.m_colour, sizeof(surface.m_colour));
				surface.m_unlit = instance.m_unlit ? 1 : 0;
				surface.m_paint = dxvk::SlRayTracingAccess::FindImage(d3d9, *work, images, instance.m_pPaint, true, instance.m_colourSrgb);
				surface.m_paintSphere = instance.m_paintSphere ? 1 : 0;
				surface.m_texCoordsPerUnit = mesh->m_texCoordsPerUnit;
			}
			if (surface.m_holes == kNoImage)
			{
				written.flags |= VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;
			}
			surfaces[i] = surface;
			written.instanceCustomIndex = i;
			written.accelerationStructureReference = mesh->m_structure.m_address;
			*instances = written;
		}
		g_SlRayTracing_stats.m_instances = view.m_instanceCount;
		g_SlRayTracing_stats.m_built += static_cast<unsigned int>(work->m_builds.size());

		FrameConstants& constants = work->m_constants;
		memcpy(constants.m_eye, view.m_eye, sizeof(constants.m_eye));
		memcpy(constants.m_right, view.m_right, sizeof(constants.m_right));
		memcpy(constants.m_up, view.m_up, sizeof(constants.m_up));
		memcpy(constants.m_forward, view.m_forward, sizeof(constants.m_forward));
		memcpy(constants.m_light, view.m_light, sizeof(constants.m_light));
		memcpy(constants.m_depthScale, view.m_depthScale, sizeof(constants.m_depthScale));
		constants.m_size[0] = view.m_width;
		constants.m_size[1] = view.m_height;
		constants.m_surfaces = work->m_data->getSliceInfo().gpuAddress + surfacesOffset;
		const VkDeviceSize size = VkDeviceSize(view.m_width) * view.m_height * sizeof(float);
		const VkDeviceSize whole = size * 2 + VkDeviceSize((view.m_width + 7) / 8) * ((view.m_height + 7) / 8) * sizeof(uint32_t);
		if (state.m_pixels == nullptr || state.m_pixels->info().size < whole)
		{
			state.m_pixels = MakeBuffer(*device, whole, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		}
		work->m_pixels = state.m_pixels;
		constants.m_distances = work->m_pixels->getSliceInfo().gpuAddress;
		constants.m_lights = constants.m_distances + size;
		constants.m_tiles = constants.m_lights + size;
		constants.m_softness = view.m_softness;
		memcpy(work->m_data->mapPtr(0), &constants, sizeof(constants));

		if (state.m_scene == nullptr || state.m_scene->m_capacity < view.m_instanceCount)
		{
			const dxvk::Rc<Scene> scene = new Scene;
			scene->m_capacity = static_cast<uint32_t>(Align(view.m_instanceCount, 1024) + 1024);
			const VkAccelerationStructureGeometryKHR geometry = GetInstanceGeometry(0);
			scene->m_structure.Create(*device, tracer, GetSceneBuild(geometry), scene->m_capacity);
			state.m_scene = scene;
		}
		work->m_scene = state.m_scene;
		scratch = std::max(scratch, state.m_scene->m_structure.m_scratch) + g_scratchAlignment;
		if (state.m_scratch == nullptr || state.m_scratch->info().size < scratch)
		{
			state.m_scratch = MakeBuffer(*device, scratch, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		}
		work->m_scratch = state.m_scratch;
		dxvk::SlRayTracingAccess::Emit(d3d9, work);
		state.m_view = work;
		return true;
	}
	catch (const dxvk::DxvkError& error)
	{
		GiveUp(error.message().c_str());
		return false;
	}
}

namespace
{
	// more drawn of the last view: change gives the work what the step needs, with only the view's scene and constants in it
	template <typename Change> bool DrawMore(IDirect3DDevice9* direct3D, uint32_t step, uint32_t time, IDirect3DTexture9* const (&textures)[3], Change change)
	{
		const dxvk::Rc<Work> view = GetState().m_view;
		if (!g_usable || view == nullptr)
		{
			return false;
		}
		dxvk::Rc<dxvk::DxvkImage> images[3];
		for (uint32_t i = 0; i < 3; ++i)
		{
			if (textures[i] != 0)
			{
				images[i] = dxvk::GetCommonTexture(textures[i])->GetImage();
				if (images[i] == nullptr)
				{
					return false;
				}
			}
		}
		dxvk::D3D9DeviceEx* const d3d9 = static_cast<dxvk::D3D9DeviceEx*>(direct3D);
		const dxvk::D3D9DeviceLock lock = d3d9->LockDevice();
		try
		{
			const dxvk::Rc<Work> work = new Work;
			work->m_tracer = view->m_tracer;
			work->m_view = view;
			work->m_step = step;
			work->m_firstTime = time;
			work->m_endTime = time + 1;
			work->m_scene = view->m_scene;
			work->m_depth = view->m_depth;
			work->m_mask = images[0];
			work->m_normals = images[1];
			work->m_colour = images[2];
			work->m_width = view->m_width;
			work->m_height = view->m_height;
			work->m_constants = view->m_constants;
			work->m_probes = view->m_probes;
			change(d3d9, *work);
			const size_t lampsSize = work->m_lamps.size() * sizeof(SlRayLamp);
			const size_t updatesSize = work->m_updates.size() * sizeof(SlRayProbe);
			work->m_data = MakeBuffer(*d3d9->GetDXVKDevice(), sizeof(FrameConstants) + lampsSize + updatesSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, kUploadMemory);
			work->m_constants.m_lampCount = static_cast<uint32_t>(work->m_lamps.size());
			work->m_constants.m_lamps = work->m_data->getSliceInfo().gpuAddress + sizeof(FrameConstants);
			work->m_constants.m_updates = work->m_constants.m_lamps + lampsSize;
			memcpy(work->m_data->mapPtr(0), &work->m_constants, sizeof(FrameConstants));
			memcpy(work->m_data->mapPtr(sizeof(FrameConstants) + lampsSize), work->m_updates.data(), updatesSize);
			memcpy(work->m_data->mapPtr(sizeof(FrameConstants)), work->m_lamps.data(), lampsSize);
			dxvk::SlRayTracingAccess::Emit(d3d9, work);
			return true;
		}
		catch (const dxvk::DxvkError& error)
		{
			GiveUp(error.message().c_str());
			return false;
		}
	}
}

bool SlRayTracing_DrawOcclusion(IDirect3DDevice9* device, const SlRayOcclusion& occlusion)
{
	return DrawMore(device, kStep_Occlusion, kTime_Occlusion, { occlusion.m_pTarget, occlusion.m_pNormals, 0 }, [&](dxvk::D3D9DeviceEx*, Work& work)
	{
		work.m_constants.m_radius = occlusion.m_radius;
		work.m_constants.m_quality = occlusion.m_quality;
	});
}

namespace
{
	void SetLights(dxvk::D3D9DeviceEx* d3d9, Work& work, const SlRayLights& lights)
	{
		for (IDirect3DBaseTexture9* const volume : lights.m_pBounced)
		{
			const dxvk::Rc<dxvk::DxvkImageView> view = dxvk::SlRayTracingAccess::GetView(d3d9, volume, false);
			if (view != nullptr)
			{
				work.m_volumes.push_back({ view, true });
			}
		}
		work.m_lamps.assign(lights.m_pLamps, lights.m_pLamps + lights.m_lampCount);
		FrameConstants& constants = work.m_constants;
		constants.m_lampShadows = lights.m_lampShadows ? 1 : 0;
		for (uint32_t i = 0; i < 3; ++i)
		{
			constants.m_sun[i] = lights.m_sun[i];
			constants.m_ambient[i] = lights.m_ambient[i];
			constants.m_bounced[i] = work.m_volumes.size() == kVolumes ? lights.m_bounced[i] : 0.0f;
			constants.m_bouncedFrom[i] = lights.m_bouncedFrom[i];
			constants.m_bouncedScale[i] = 1.0f / (lights.m_bouncedTo[i] - lights.m_bouncedFrom[i]);
		}
	}
}

bool SlRayTracing_DrawBounced(IDirect3DDevice9* device, const SlRayBounced& bounced)
{
	return DrawMore(device, kStep_Bounced, kTime_Bounced, { bounced.m_pTarget, bounced.m_pNormals, bounced.m_pColour }, [&](dxvk::D3D9DeviceEx* d3d9, Work& work)
	{
		SetLights(d3d9, work, bounced.m_lights);
		dxvk::Rc<dxvk::DxvkBuffer>& probes = GetState().m_probes[bounced.m_view];
		work.m_emptyProbes = bounced.m_empty || probes == nullptr;
		if (probes == nullptr)
		{
			probes = MakeBuffer(*d3d9->GetDXVKDevice(), SlRayBounced::kLevels * SlRayBounced::kProbes * kProbeSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
		}
		work.m_probes = probes;
		work.m_updates.assign(bounced.m_pProbes, bounced.m_pProbes + bounced.m_probeCount);
		FrameConstants& constants = work.m_constants;
		constants.m_levels = SlRayBounced::kLevels;
		constants.m_probes = probes->getSliceInfo().gpuAddress;
		memcpy(constants.m_corners, bounced.m_corners, sizeof(constants.m_corners));
		memcpy(constants.m_sky, bounced.m_sky, sizeof(constants.m_sky));
		constants.m_settle = bounced.m_settle;
		constants.m_quality = bounced.m_quality;
		memcpy(constants.m_diffuse, bounced.m_diffuse, sizeof(constants.m_diffuse));
		memcpy(constants.m_specular, bounced.m_specular, sizeof(constants.m_specular));
		// (for the reflections)
		work.m_view->m_constants = constants;
		work.m_view->m_probes = probes;
	});
}

bool SlRayTracing_DrawReflections(IDirect3DDevice9* device, const SlRayReflections& reflections)
{
	return DrawMore(device, kStep_Reflections, kTime_Reflections, { reflections.m_pTarget, reflections.m_pRays, reflections.m_pColour }, [&](dxvk::D3D9DeviceEx* d3d9, Work& work)
	{
		work.m_width = (work.m_width + 1) / 2;
		work.m_height = (work.m_height + 1) / 2;
		SetLights(d3d9, work, reflections.m_lights);
	});
}

bool SlRayTracing_DrawShine(IDirect3DDevice9* device, const SlRayShine& shine)
{
	return DrawMore(device, kStep_Shine, kTime_Shine, { shine.m_pTarget, shine.m_pShine, 0 }, [&](dxvk::D3D9DeviceEx* d3d9, Work& work)
	{
		SetLights(d3d9, work, shine.m_lights);
	});
}

bool SlRayTracing_DrawWater(IDirect3DDevice9* device, IDirect3DTexture9* rays, IDirect3DTexture9* target)
{
	return DrawMore(device, kStep_Water, kTime_Water, { target, rays, 0 }, [](dxvk::D3D9DeviceEx*, Work&) {});
}

bool SlRayTracing_DrawLamps(IDirect3DDevice9* device, const SlRayLampLight& light)
{
	return DrawMore(device, kStep_Lamps, kTime_Lamps, { light.m_pTarget, light.m_pNormals, light.m_pLight }, [&](dxvk::D3D9DeviceEx* d3d9, Work& work)
	{
		SetLights(d3d9, work, light.m_lights);
	});
}

#else

void SlRayTracing_Choose(bool)
{
}

bool SlRayTracing_IsChosen()
{
	return false;
}

bool SlRayTracing_IsAvailable()
{
	return false;
}

void SlRayTracing_TakeTimes(double times[10])
{
	times[0] = times[1] = times[2] = times[3] = times[4] = times[5] = times[6] = times[7] = times[8] = times[9] = 0.0;
}

VkBufferUsageFlags SlRayTracing_GetBufferUsage()
{
	return 0;
}

VkResult SlRayTracing_CreateDevice(const dxvk::vk::InstanceFn& vk, VkPhysicalDevice physical, const VkDeviceCreateInfo& info, VkDevice* device)
{
	return vk.vkCreateDevice(physical, &info, nullptr, device);
}

SlRayMesh* SlRayTracing_CreateMesh(IDirect3DDevice9*, const SlRayMeshSource&)
{
	return 0;
}

void SlRayTracing_ReleaseMesh(SlRayMesh*&)
{
}

bool SlRayTracing_DrawView(IDirect3DDevice9*, const SlRayView&)
{
	return false;
}

bool SlRayTracing_DrawOcclusion(IDirect3DDevice9*, const SlRayOcclusion&)
{
	return false;
}

bool SlRayTracing_DrawReflections(IDirect3DDevice9*, const SlRayReflections&)
{
	return false;
}

bool SlRayTracing_DrawBounced(IDirect3DDevice9*, const SlRayBounced&)
{
	return false;
}

bool SlRayTracing_DrawShine(IDirect3DDevice9*, const SlRayShine&)
{
	return false;
}

bool SlRayTracing_DrawWater(IDirect3DDevice9*, IDirect3DTexture9*, IDirect3DTexture9*)
{
	return false;
}

bool SlRayTracing_DrawLamps(IDirect3DDevice9*, const SlRayLampLight&)
{
	return false;
}

#endif
