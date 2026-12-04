#ifndef SF_H
#define SF_H

#include <stdint.h>
#include <assert.h>

#define SF_ENV_OS_WINDOWS 0
#define SF_ENV_OS_MACOS   0
#define SF_ENV_OS_LINUX   0
#define SF_ENV_OS_UNKNOWN 0

#if defined(_WIN32) || defined(_WIN64)
	#undef  SF_ENV_OS_WINDOWS
	#define SF_ENV_OS_WINDOWS 1
	#define SF_ENV_OS_NAME "Windows"
#elif defined(__APPLE__) && defined(__MACH__)
	#undef  SF_ENV_OS_MACOS
	#define SF_ENV_OS_MACOS 1
	#define SF_ENV_OS_NAME "macOS"
#elif defined(__linux__) || defined(__linux)
	#undef  SF_ENV_OS_LINUX
	#define SF_ENV_OS_LINUX 1
	#define SF_ENV_OS_NAME "Linux"
#else
	#undef  SF_ENV_OS_UNKNOWN
	#define SF_ENV_OS_UNKNOWN 1
	#define SF_ENV_OS_NAME "Unknown OS"
#endif

#define SF_ENV_COMPILER_CLANG   0
#define SF_ENV_COMPILER_GCC     0
#define SF_ENV_COMPILER_MSVC    0
#define SF_ENV_COMPILER_UNKNOWN 0

#if defined(__clang__)
	#undef  SF_ENV_COMPILER_CLANG
	#define SF_ENV_COMPILER_CLANG 1
	#define SF_ENV_COMPILER_NAME "Clang"
#elif defined(__GNUC__)
	#undef  SF_ENV_COMPILER_GCC
	#define SF_ENV_COMPILER_GCC 1
	#define SF_ENV_COMPILER_NAME "GCC"
#elif defined(_MSC_VER)
	#undef  SF_ENV_COMPILER_MSVC
	#define SF_ENV_COMPILER_MSVC 1
	#define SF_ENV_COMPILER_NAME "MSVC"
#else
	#undef  SF_ENV_COMPILER_UNKNOWN
	#define SF_ENV_COMPILER_UNKNOWN 1
	#define SF_ENV_COMPILER_NAME "Unknown compiler"
#endif

#define SF_ENV_ARCH_X86_64  0
#define SF_ENV_ARCH_X86     0
#define SF_ENV_ARCH_ARM64   0
#define SF_ENV_ARCH_ARM     0
#define SF_ENV_ARCH_UNKNOWN 0

#if defined(__x86_64__) || defined(__x86_64) || defined(__amd64__)  || defined(__amd64)  || defined(_M_X64) || defined(_M_AMD64)
	#undef  SF_ENV_ARCH_X86_64
	#define SF_ENV_ARCH_X86_64 1
	#define SF_ENV_ARCH_NAME "x86_64"
	#define SF_ENV_ARCH_BITS 64
#elif defined(__i386__) || defined(__i386) || defined(_M_IX86)  || defined(_X86_)
	#undef  SF_ENV_ARCH_X86
	#define SF_ENV_ARCH_X86 1
	#define SF_ENV_ARCH_NAME "x86"
	#define SF_ENV_ARCH_BITS 32
#elif defined(__aarch64__) || defined(_M_ARM64) || defined(_M_ARM64EC)
	#undef  SF_ENV_ARCH_ARM64
	#define SF_ENV_ARCH_ARM64 1
	#define SF_ENV_ARCH_NAME "ARM64"
	#define SF_ENV_ARCH_BITS 64
#elif defined(__arm__) || defined(__arm) || defined(_M_ARM)
	#undef  SF_ENV_ARCH_ARM
	#define SF_ENV_ARCH_ARM 1
	#define SF_ENV_ARCH_NAME "ARM"
	#define SF_ENV_ARCH_BITS 32
#else
	#undef  SF_ENV_ARCH_UNKNOWN
	#define SF_ENV_ARCH_UNKNOWN 1
	#define SF_ENV_ARCH_NAME "Unknown architecture"
	#define SF_ENV_ARCH_BITS 0
#endif


#define SF_OFFSET_OF(type, name) ((intptr_t)&(((type *)NULL)->name))
#define SF_SIZE(a) (sizeof(a) / sizeof(0 [a]))
#define SF_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SF_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SF_CLAMP(v, l, h) SF_MAX(SF_MIN(v, h), l)
#define SF_FALSE 0
#define SF_TRUE 1
#define SF_KB(n) ((u64)(n) * 1024)
#define SF_MB(n) ((u64)(n) * 1024 * 1024)
#define SF_GB(n) ((u64)(n) * 1024 * 1024 * 1024)
#define SF_UNUSED(x) (void)(x)

#define SF_STATIC_ASSERT(e, msg) ((void)sizeof(char[(e) ? 1 : -1]))
#define SF_ASSERT assert
#define SF_STRING(str) sf_string_from_literal(str, SF_SIZE(str) - 1)

#define SF_ARRAY_INIT(a, value)                     \
	do {                                        \
		size_t i_;                          \
		for (i_ = 0; i_ < SF_SIZE(a); ++i_) \
			(a)[i_] = value;            \
	} while (0)

#define SF_MEMORY_COPY(destination, source, size)                                     \
	do {                                                                          \
		u64 i_;                                                               \
		for (i_ = 0; i_ < size; ++i_)                                         \
			((sf_byte *)destination)[i_] = ((sf_byte const *)source)[i_]; \
	} while (0)

#define SF_MEMORY_SET(destination, value, size)                          \
	do {                                                             \
		u64 i_;                                                  \
		for (i_ = 0; i_ < size; ++i_)                            \
			((sf_byte *)destination)[i_] = ((sf_byte)value); \
	} while (0)

#define SF_SWAP(type, a, b)    \
	do {                   \
		type t_ = (a); \
		(a) = (b);     \
		(b) = t_;      \
	} while (0)

#define sf_public
#define sf_private static
#define sf_local_persist static

typedef unsigned char sf_byte;
typedef uint32_t u32;
typedef int32_t i32;
typedef uint64_t u64;

typedef int32_t sf_bool;

struct sf_arena {
	sf_byte *data;
	u64 position;
	u64 alignment;
	u64 capacity;
};

struct sf_string {
	u64 size;
	char const *data;
};

sf_public void *sf_arena_allocate(struct sf_arena *arena, u64 size);
sf_public void sf_arena_scratch(struct sf_arena *arena, u64 capacity, struct sf_arena *out);
sf_public void sf_arena_clear(struct sf_arena *arena);
sf_public struct sf_string sf_string_from_non_literal(char const *non_literal, u64 max_size);
sf_public sf_bool sf_string_compare(struct sf_string lhs, struct sf_string rhs, u64 max_size);
sf_public struct sf_string sf_string_clone(struct sf_arena *arena, struct sf_string s);
sf_public struct sf_string sf_string_null_terminate(struct sf_arena *arena, struct sf_string s);
sf_public struct sf_string sf_string_from_literal(char const *str, u64 size);

#define SF_GRAPHICS_MAX_GARBAGE_ITEM_COUNT 64
#define SF_GRAPHICS_MAX_FRAMES_IN_FLIGHT_COUNT 3
#define SF_GRAPHICS_MAX_SWAPCHAIN_IMAGE_COUNT 3
#define SF_GRAPHICS_MAX_TEXTURE_COUNT 256
#define SF_GRAPHICS_MAX_RENDER_TARGET_ATTACHMENT_COUNT 4
#define SF_GRAPHICS_MAX_DESCRIPTOR_ENTRY_COUNT 4
#define SF_GRAPHICS_MAX_DESCRIPTOR_SET_DESCRIPTOR_COUNT 4
#define SF_GRAPHICS_MAX_VERTEX_LAYOUT_ATTRIBUTE_COUNT 4
#define SF_GRAPHICS_MAX_RESOURCE_POOL_COUNT 16
#define SF_GRAPHICS_MAX_IMAGE_DESCRIPTOR_COUNT 8
#define SF_GRAPHICS_CALCULATE_MIPS (u32)-1

typedef float vec2[2];
typedef float vec3[3];

enum sf_graphics_format {
	SF_GRAPHICS_FORMAT_UNDEFINED,
	// 1 channel
	SF_GRAPHICS_FORMAT_R8_UNORM,
	SF_GRAPHICS_FORMAT_R16_UNORM,
	SF_GRAPHICS_FORMAT_R16_UINT,
	SF_GRAPHICS_FORMAT_R16_SFLOAT,
	SF_GRAPHICS_FORMAT_R32_UINT,
	SF_GRAPHICS_FORMAT_R32_SFLOAT,
	// 2 channel
	SF_GRAPHICS_FORMAT_R8G8_UNORM,
	SF_GRAPHICS_FORMAT_R16G16_UNORM,
	SF_GRAPHICS_FORMAT_R16G16_SFLOAT,
	SF_GRAPHICS_FORMAT_R32G32_UINT,
	SF_GRAPHICS_FORMAT_R32G32_SFLOAT,
	// 3 channel
	SF_GRAPHICS_FORMAT_R8G8B8_UNORM,
	SF_GRAPHICS_FORMAT_R16G16B16_UNORM,
	SF_GRAPHICS_FORMAT_R16G16B16_SFLOAT,
	SF_GRAPHICS_FORMAT_R32G32B32_UINT,
	SF_GRAPHICS_FORMAT_R32G32B32_SFLOAT,
	// 4 channel
	SF_GRAPHICS_FORMAT_B8G8R8A8_UNORM,
	SF_GRAPHICS_FORMAT_B8G8R8A8_SRGB,
	SF_GRAPHICS_FORMAT_R8G8B8A8_SRGB,
	SF_GRAPHICS_FORMAT_R8G8B8A8_UNORM,
	SF_GRAPHICS_FORMAT_R16G16B16A16_UNORM,
	SF_GRAPHICS_FORMAT_R16G16B16A16_SFLOAT,
	SF_GRAPHICS_FORMAT_R32G32B32A32_UINT,
	SF_GRAPHICS_FORMAT_R32G32B32A32_SFLOAT,
	// Depth/stencil
	SF_GRAPHICS_FORMAT_D16_UNORM,
	SF_GRAPHICS_FORMAT_X8_D24_UNORM_PACK32,
	SF_GRAPHICS_FORMAT_D32_SFLOAT,
	SF_GRAPHICS_FORMAT_S8_UINT,
	SF_GRAPHICS_FORMAT_D16_UNORM_S8_UINT,
	SF_GRAPHICS_FORMAT_D24_UNORM_S8_UINT,
	SF_GRAPHICS_FORMAT_D32_SFLOAT_S8_UINT
};

enum sf_graphics_clear_value_type {
	SF_GRAPHICS_CLEAR_VALUE_TYPE_NONE,
	SF_GRAPHICS_CLEAR_VALUE_TYPE_COLOR,
	SF_GRAPHICS_CLEAR_VALUE_TYPE_DEPTH_STENCIL
};

enum sf_graphics_descriptor_type {
	SF_GRAPHICS_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
	SF_GRAPHICS_DESCRIPTOR_TYPE_STORAGE_BUFFER,
	SF_GRAPHICS_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
	SF_GRAPHICS_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC,
	SF_GRAPHICS_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,
	SF_GRAPHICS_DESCRIPTOR_TYPE_TEXTURE,
	SF_GRAPHICS_DESCRIPTOR_TYPE_SAMPLER
};

enum sf_graphics_sample_count {
	SF_GRAPHICS_SAMPLE_COUNT_1,
	SF_GRAPHICS_SAMPLE_COUNT_2,
	SF_GRAPHICS_SAMPLE_COUNT_4,
	SF_GRAPHICS_SAMPLE_COUNT_8,
	SF_GRAPHICS_SAMPLE_COUNT_16
};

enum sf_graphics_image_type {
	SF_GRAPHICS_IMAGE_TYPE_1D,
	SF_GRAPHICS_IMAGE_TYPE_2D,
	SF_GRAPHICS_IMAGE_TYPE_3D,
	SF_GRAPHICS_IMAGE_TYPE_CUBE
};

enum sf_graphics_image_usage {
	SF_GRAPHICS_IMAGE_USAGE_UNDEFINED = 0X00000000,
	SF_GRAPHICS_IMAGE_USAGE_TRANSFER_SOURCE = 0X00000001,
	SF_GRAPHICS_IMAGE_USAGE_TRANSFER_DESTINATION = 0X00000002,
	SF_GRAPHICS_IMAGE_USAGE_SAMPLED = 0X00000004,
	SF_GRAPHICS_IMAGE_USAGE_STORAGE = 0X00000008,
	SF_GRAPHICS_IMAGE_USAGE_COLOR_ATTACHMENT = 0X00000010,
	SF_GRAPHICS_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT = 0X00000020,
	SF_GRAPHICS_IMAGE_USAGE_RESOLVE_SOURCE = 0X00000040,
	SF_GRAPHICS_IMAGE_USAGE_RESOLVE_DESTINATION = 0X00000080,
	SF_GRAPHICS_IMAGE_USAGE_PRESENT = 0X00000100
};
typedef u32 sf_graphics_image_usage_flags;

enum sf_graphics_buffer_usage {
	SF_GRAPHICS_BUFFER_USAGE_TRANSFER_SOURCE = 0x00000001,
	SF_GRAPHICS_BUFFER_USAGE_TRANSFER_DESTINATION = 0x00000002,
	SF_GRAPHICS_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER = 0x00000004,
	SF_GRAPHICS_BUFFER_USAGE_STORAGE_TEXEL_BUFFER = 0x00000008,
	SF_GRAPHICS_BUFFER_USAGE_UNIFORM_BUFFER = 0x00000010,
	SF_GRAPHICS_BUFFER_USAGE_STORAGE_BUFFER = 0x00000020,
	SF_GRAPHICS_BUFFER_USAGE_INDEX_BUFFER = 0x00000040,
	SF_GRAPHICS_BUFFER_USAGE_VERTEX_BUFFER = 0x00000080,
	SF_GRAPHICS_BUFFER_USAGE_INDIRECT_BUFFER = 0x00000100,
	SF_GRAPHICS_BUFFER_USAGE_SHADER_DEVICE_ADDRESS = 0x00000200,
	SF_GRAPHICS_BUFFER_USAGE_DESCRIPTOR_HEAP = 0x00000400
};
typedef u32 sf_graphics_buffer_usage_flags;

enum sf_graphics_memory_property {
	SF_GRAPHICS_MEMORY_PROPERTY_DEVICE_LOCAL = 0x00000001,
	SF_GRAPHICS_MEMORY_PROPERTY_CPU_VISIBLE = 0x00000002,
	SF_GRAPHICS_MEMORY_PROPERTY_LAZILY_ALLOCATED = 0x00000004,
	SF_GRAPHICS_MEMORY_PROPERTY_PROTECTED = 0x0000008,
	SF_GRAPHICS_MEMORY_PROPERTY_DEVICE_ADDRESS = 0x00000010
};
typedef u32 sf_graphics_memory_property_flags;

enum sf_graphics_command_buffer_usage {
	SF_GRAPHICS_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT = 0x0000001
};
typedef u32 sf_graphics_command_buffer_usage_flags;

struct sf_graphics_device;
struct sf_graphics_swapchain;
struct sf_graphics_image;
struct sf_graphics_buffer;
struct sf_graphics_semaphore;
struct sf_graphics_fence;
struct sf_graphics_shader;
struct sf_graphics_render_target;
struct sf_graphics_dynamic_buffer;
struct sf_graphics_frame;
struct sf_graphics_pipeline;
struct sf_graphics_context;
struct sf_graphics_command_buffer;
struct sf_graphics_memory_allocation;

typedef void (*sf_graphics_create_surface_callback)(void *data, struct sf_graphics_device *device);
typedef void (*sf_graphics_request_surface_dimensions_callback)(void *data, u32 *width, u32 *height);

struct sf_graphics_device_create_info {
	struct sf_string application_name;

	void *plataform_data;
	sf_graphics_create_surface_callback create_surface;
	sf_graphics_request_surface_dimensions_callback request_surface_dimensions;

	struct {
		sf_bool request_enable_validation_layers;

		u32 instance_extension_count;
		char const **instance_extensions;

		u32 instance_layer_count;
		char const **instance_layers;

		u32 device_extension_count;
		char const **device_extensions;
	} vk;
};

struct sf_graphics_image_create_info {
	enum sf_graphics_image_type type;
	sf_graphics_image_usage_flags usage;
	enum sf_graphics_format format;
	enum sf_graphics_sample_count sample_count;
	sf_graphics_memory_property_flags memory_properties;
	u32 width;
	u32 height;
	u32 mips;
};

struct sf_graphics_buffer_create_info {
	u64 size;
	u64 uniform_struct_size;
	sf_graphics_buffer_usage_flags usage;
	sf_graphics_memory_property_flags memory_properties;
};

struct sf_graphics_clear_value_rgba {
	float r;
	float g;
	float b;
	float a;
};

struct sf_graphics_clear_value_depth_stencil {
	float depth;
	u32 stencil;
};

union sf_graphics_clear_value_data {
	struct sf_graphics_clear_value_rgba rgba;
	struct sf_graphics_clear_value_depth_stencil depth_stencil;
};

struct sf_graphics_clear_value {
	enum sf_graphics_clear_value_type type;
	union sf_graphics_clear_value_data data;
};

struct sf_graphics_swapchain_create_info {
	u32 requested_image_count;
	sf_bool requested_enable_vsync;
	enum sf_graphics_sample_count sample_count;
	struct sf_graphics_clear_value color_clear_value;
	struct sf_graphics_clear_value depth_stencil_clear_value;
};

struct sf_graphics_vertex_layout_attribute {
	enum sf_graphics_format format;
	u32 offset;
};

struct sf_graphics_vertex_layout {
	u32 stride;
	u32 attribute_count;
	struct sf_graphics_vertex_layout_attribute attributes[SF_GRAPHICS_MAX_VERTEX_LAYOUT_ATTRIBUTE_COUNT];
};

struct sf_graphics_pipeline_create_info {
	struct sf_graphics_vertex_layout vertex_layout;
	struct sf_graphics_render_target const *reference_render_target; // Set as NULL to use default render target
	struct sf_graphics_shader const *vertex_shader;
	struct sf_graphics_shader const *fragment_shader;
};

struct sf_graphics_context_create_info {
	struct sf_arena *arena;
	
	u32 buffering_count;
	
	struct sf_graphics_device_create_info device_info;
	struct sf_graphics_swapchain_create_info swapchain_info;
};

struct sf_graphics_vertex {
	vec3 position;
	vec3 normal;
	vec2 uv;
};

struct sf_graphics_default_uniform {
	char data[64];
};

struct sf_graphics_vertex_33 {
	vec3 position;
	vec3 color;
};

sf_public struct sf_graphics_context *sf_graphics_create_context(struct sf_arena *arena, struct sf_graphics_context_create_info *create_info);
sf_public void sf_graphics_destroy_context(struct sf_graphics_context *context);

sf_public void sf_graphics_begin_frame(struct sf_graphics_context *context);
sf_public void sf_graphics_end_frame(struct sf_graphics_context *context);

sf_public struct sf_graphics_pipeline *sf_graphics_create_pipeline(struct sf_graphics_context *context, struct sf_graphics_pipeline_create_info const *info);
sf_public void sf_graphics_destroy_pipeline(struct sf_graphics_context *context, struct sf_graphics_pipeline *pipeline);

sf_public struct sf_graphics_image *sf_graphics_create_image(struct sf_graphics_context *context, struct sf_graphics_image_create_info const *info);
sf_public void sf_graphics_destroy_image(struct sf_graphics_context *context, struct sf_graphics_image *image);

sf_public struct sf_graphics_buffer *sf_graphics_create_buffer(struct sf_graphics_context *context, struct sf_graphics_buffer_create_info const *info);
sf_public void sf_graphics_destroy_buffer(struct sf_graphics_context *context, struct sf_graphics_buffer *buffer);

sf_public struct sf_graphics_shader *sf_graphics_create_shader(struct sf_graphics_context *context, u64 spirv_code_size_in_bytes, void const *spirv_code);
sf_public struct sf_graphics_shader *sf_graphics_create_shader_from_file(struct sf_arena *arena, struct sf_graphics_context *context, struct sf_string path);
sf_public void sf_graphics_destroy_shader(struct sf_graphics_context *context, struct sf_graphics_shader *shader);

sf_public void sf_graphics_command_bind_pipeline_to_current_frame(struct sf_graphics_context *context, struct sf_graphics_pipeline *pipeline);

sf_public void *sf_graphics_command_allocate_and_bind_immediate_vertex_memory_to_current_frame(struct sf_graphics_context *context, u64 size);
sf_public void *sf_graphics_command_allocate_and_bind_immediate_index_memory_to_current_frame(struct sf_graphics_context *context, u64 size);
sf_public void *sf_graphics_command_allocate_and_bind_immediate_uniform_memory_to_current_frame(struct sf_graphics_context *context, u64 size);

sf_public void sf_graphics_command_bind_image_to_slot0(struct sf_graphics_context *context, struct sf_graphics_image *image);
sf_public void sf_graphics_command_bind_image_to_slot1(struct sf_graphics_context *context, struct sf_graphics_image *image);

sf_public void sf_graphics_command_draw_indexed(struct sf_graphics_context *context, u32 index_count, u32 instance_count, u32 first_index, i32 vertex_offset, u32 first_instance);

struct sf_os_window;

sf_public struct sf_string sf_os_load_file_into_string(struct sf_arena *arena, struct sf_string path);

sf_public sf_bool sf_os_init(void);
sf_public void sf_os_shutdown(void);

sf_public struct sf_os_window *sf_os_create_window(struct sf_arena *arena, u32 width, u32 height, struct sf_string title);
sf_public void sf_os_destroy_window(struct sf_os_window *window);

sf_public void sf_os_process_events(struct sf_os_window *window);
sf_public sf_bool sf_os_window_should_close(struct sf_os_window *window);
sf_public void sf_os_window_get_size(struct sf_os_window *window, u32 *width, u32 *height);
sf_public void sf_os_fill_graphics_context_create_info(struct sf_arena *arena, struct sf_os_window *window, struct sf_graphics_context_create_info *info);

sf_public void *sf_image_load_from_file(struct sf_arena *arena, struct sf_string path, u32 *width, u32 *height, enum sf_graphics_format *format);
sf_public void sf_image_free(void *image_data);


#endif
