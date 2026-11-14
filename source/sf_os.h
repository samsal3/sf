#ifndef SF_OS_H
#define SF_OS_H

#include "sf_core.h"

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

struct sf_graphics_context_create_info;

struct sf_os_window {
	u32 width;
	u32 height;
	struct  {
		GLFWwindow *window;
	} glfw;
};

sf_public struct sf_string sf_os_load_file_into_string(struct sf_arena *arena, struct sf_string path);

sf_public struct sf_os_window *sf_os_create_window(struct sf_arena *arena, u32 width, u32 height, struct sf_string title);
sf_public void sf_os_destroy_window(struct sf_os_window *window);

sf_public void sf_os_process_events(struct sf_os_window *window);
sf_public sf_bool sf_os_window_should_close(struct sf_os_window *window);
sf_public void sf_os_fill_graphics_context_create_info(struct sf_arena *arena, struct sf_os_window *window, struct sf_graphics_context_create_info *info);


#endif
