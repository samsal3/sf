#ifndef SF_VULKAN_H
#define SF_VULKAN_H

#include "sf.h"

#include <vulkan/vulkan.h>

struct sf_graphics_device {
	struct sf_graphics_device_create_info info;

	struct {
		VkAllocationCallbacks const *allocation_callbacks;
		VkInstance instance;
		VkDebugUtilsMessengerEXT validation_messenger;
		VkSurfaceKHR surface;

		VkPhysicalDevice physical_device;
		VkPhysicalDeviceProperties physical_device_properties;
		VkPhysicalDeviceFeatures physical_device_features;
		VkPhysicalDeviceFeatures enabled_physical_device_features;
		VkSurfaceCapabilitiesKHR physical_device_surface_capabilities;
		VkDevice device;

		u32 graphics_queue_family_index;
		u32 present_queue_family_index;
		u32 compute_queue_family_index;

		VkQueue graphics_queue;
		VkQueue present_queue;
		VkQueue compute_queue;


		VkDescriptorPool global_descriptor_pool;
		VkDescriptorSetLayout image_descriptor_set_layout;
		VkDescriptorSetLayout uniform_descriptor_set_layout;
		VkDescriptorSetLayout dynamic_uniform_descriptor_set_layout;
		VkPipelineLayout general_pipeline_layout;
		VkSampler linear_sampler;

		PFN_vkCreateDebugUtilsMessengerEXT create_debug_utils_messenger_ext;
		PFN_vkDestroyDebugUtilsMessengerEXT destroy_debug_utils_messenger_ext;
	} vk;
};

struct sf_graphics_memory_allocation {
	u32 size;
	struct {
		VkDeviceMemory memory;
	} vk;
};

struct sf_graphics_image {
	struct sf_graphics_image_create_info info;

	struct sf_graphics_memory_allocation *memory;

	struct  {
		VkImage image;
		VkDeviceMemory memory;
		VkImageView image_view;
		VkDescriptorSet descriptor_set;
		VkImage not_owned_image;
	} vk;
};

struct sf_graphics_buffer {
	struct sf_graphics_buffer_create_info info;

	void *cpu_mapped_data;
	sf_bool is_dynamic;

	struct {
		VkBuffer buffer;
		VkDeviceMemory memory;
		VkDescriptorSet descriptor_set;
	} vk;
};

struct sf_graphics_command_buffer {
	sf_bool is_recording;
	sf_bool is_executable;
	sf_graphics_command_buffer_usage_flags usage;

	struct {
		VkCommandPool command_pool;
		VkCommandBuffer command_buffer;
	} vk;
};

struct sf_graphics_semaphore {
	struct {
		VkSemaphore semaphore;
	} vk;
};

struct sf_graphics_fence {
	struct {
		VkFence fence;
	} vk;
};

struct sf_graphics_shader {
	struct {
		VkShaderModule shader;
	} vk;
};

struct sf_graphics_swapchain {
	struct sf_graphics_swapchain_create_info info;

	u32 width;
	u32 height;

	sf_bool is_vsync_enabled;

	enum sf_graphics_format color_format;
	enum sf_graphics_format depth_stencil_format;

	u32 clamped_requested_image_count;

	u32 image_count;
	struct sf_graphics_image *images[SF_GRAPHICS_MAX_SWAPCHAIN_IMAGE_COUNT];

	u32 draw_complete_semaphore_count;
	struct sf_graphics_semaphore *draw_complete_semaphores[SF_GRAPHICS_MAX_SWAPCHAIN_IMAGE_COUNT];

	u32 render_target_count;
	struct sf_graphics_render_target *render_targets[SF_GRAPHICS_MAX_SWAPCHAIN_IMAGE_COUNT];

	u32 current_image_index;

	struct {
		VkSwapchainKHR swapchain;
		VkColorSpaceKHR color_space;
		VkPresentModeKHR present_mode;
	} vk;
};

struct sf_graphics_render_target_create_info {
	u32 width; 
	u32 height; 
	enum sf_graphics_format color_attachment_format; 
	struct sf_graphics_clear_value color_clear_value;

	enum sf_graphics_sample_count sample_count;

	enum sf_graphics_format depth_stencil_attachment_format;
	struct sf_graphics_clear_value depth_stencil_clear_value;

	sf_bool output_image_will_be_presented;
	struct sf_graphics_image *output_image;
};

struct sf_graphics_render_target {
	struct sf_graphics_render_target_create_info info;

	struct sf_graphics_image *color_attachment;
	struct sf_graphics_image *resolve_attachment;
	struct sf_graphics_image *depth_stencil_attachment;

	struct {
		VkRenderPass render_pass;
		VkFramebuffer framebuffer;
	} vk;
};

struct sf_graphics_dynamic_buffer_allocation {
	struct sf_graphics_buffer *buffer;
	u64 offset64;
	u32 offset32;
	void *memory;
};

struct sf_graphics_dynamic_buffer {
	struct sf_graphics_buffer *buffer;

	struct sf_arena mapped_buffer_arena;

	u32 garbage_buffer_count;
	struct sf_graphics_buffer *garbage_buffers[SF_GRAPHICS_MAX_GARBAGE_ITEM_COUNT];
};

struct sf_graphics_frame {
	struct sf_graphics_semaphore *image_acquired_semaphore;
	struct sf_graphics_fence *in_flight_fence;
	struct sf_graphics_command_buffer *command_buffer;

	struct sf_graphics_dynamic_buffer *uniform_buffer;
	struct sf_graphics_dynamic_buffer *index_buffer;
	struct sf_graphics_dynamic_buffer *vertex_buffer;
};

struct sf_graphics_pipeline {
	struct sf_graphics_pipeline_create_info info;

	struct {
		VkPipeline pipeline;
	} vk;
};

struct sf_graphics_context {
	struct sf_graphics_context_create_info info;

	struct sf_arena arena;

	struct sf_graphics_device *device;

	u32 current_swapchain_arena_index;
	struct sf_arena swapchain_arenas[2];

	struct sf_graphics_swapchain *swapchain;

	sf_bool skip_end_frame;
	u32 current_frame_index;
	u32 frame_count;

	struct sf_graphics_image *default_bound_image;


	struct sf_graphics_frame *frames[SF_GRAPHICS_MAX_FRAMES_IN_FLIGHT_COUNT];
};

sf_public char const **sf_os_get_required_vulkan_instance_extensions(u32 *count);
sf_public VkResult sf_os_create_vulkan_surface(struct sf_os_window *window, VkInstance instance, VkAllocationCallbacks const *allocation_callbacks, VkSurfaceKHR *surface);

#endif
