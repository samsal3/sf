#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <poll.h>

#include "sf_wayland.h"

#define SF_OS_WAYLAND_INTERFACE_NAME_MAX 256

sf_private struct sf_os_wayland_state sf_os_wayland;

sf_private sf_bool sf_os_wayland_interface_is(char const *interface, struct wl_interface const *expected) {
	return sf_string_compare(sf_string_from_non_literal(interface, SF_OS_WAYLAND_INTERFACE_NAME_MAX), sf_string_from_non_literal(expected->name, SF_OS_WAYLAND_INTERFACE_NAME_MAX), SF_OS_WAYLAND_INTERFACE_NAME_MAX);
}

sf_private void sf_os_wayland_wm_base_ping(void *data, struct xdg_wm_base *wm_base, u32 serial) {
	SF_UNUSED(data);
	xdg_wm_base_pong(wm_base, serial);
}

sf_private struct xdg_wm_base_listener const sf_os_wayland_wm_base_listener = {
    sf_os_wayland_wm_base_ping,
};

sf_private void sf_os_wayland_registry_global(void *data, struct wl_registry *registry, u32 name, char const *interface, u32 version) {
	SF_UNUSED(data);

	if (!interface)
		return;

	if (!sf_os_wayland.compositor && sf_os_wayland_interface_is(interface, &wl_compositor_interface)) {
		sf_os_wayland.compositor = wl_registry_bind(registry, name, &wl_compositor_interface, SF_MIN(version, 4));
	} else if (!sf_os_wayland.wm_base && sf_os_wayland_interface_is(interface, &xdg_wm_base_interface)) {
		sf_os_wayland.wm_base = wl_registry_bind(registry, name, &xdg_wm_base_interface, 1);
		if (sf_os_wayland.wm_base)
			xdg_wm_base_add_listener(sf_os_wayland.wm_base, &sf_os_wayland_wm_base_listener, NULL);
	} else if (!sf_os_wayland.decoration_manager && sf_os_wayland_interface_is(interface, &zxdg_decoration_manager_v1_interface)) {
		sf_os_wayland.decoration_manager = wl_registry_bind(registry, name, &zxdg_decoration_manager_v1_interface, 1);
	}
}

sf_private void sf_os_wayland_registry_global_remove(void *data, struct wl_registry *registry, u32 name) {
	SF_UNUSED(data);
	SF_UNUSED(registry);
	SF_UNUSED(name);
}

sf_private struct wl_registry_listener const sf_os_wayland_registry_listener = {
    sf_os_wayland_registry_global,
    sf_os_wayland_registry_global_remove,
};

sf_private void sf_os_wayland_xdg_surface_configure(void *data, struct xdg_surface *xdg_surface, u32 serial) {
	struct sf_os_window *window = (struct sf_os_window *)data;

	xdg_surface_ack_configure(xdg_surface, serial);

	if (!window)
		return;

	if (window->pending_width && window->pending_height) {
		window->width = window->pending_width;
		window->height = window->pending_height;
	}

	window->configured = SF_TRUE;
}

sf_private struct xdg_surface_listener const sf_os_wayland_xdg_surface_listener = {
    sf_os_wayland_xdg_surface_configure,
};

sf_private void sf_os_wayland_xdg_toplevel_configure(void *data, struct xdg_toplevel *xdg_toplevel, i32 width, i32 height, struct wl_array *states) {
	struct sf_os_window *window = (struct sf_os_window *)data;

	SF_UNUSED(xdg_toplevel);
	SF_UNUSED(states);

	if (!window)
		return;

	// 0x0 means the client picks its own size: keep the current one.
	window->pending_width = width > 0 ? (u32)width : 0;
	window->pending_height = height > 0 ? (u32)height : 0;
}

sf_private void sf_os_wayland_xdg_toplevel_close(void *data, struct xdg_toplevel *xdg_toplevel) {
	struct sf_os_window *window = (struct sf_os_window *)data;

	SF_UNUSED(xdg_toplevel);

	if (window)
		window->should_close = SF_TRUE;
}

// Bound at version 1, so configure_bounds and wm_capabilities are never sent.
sf_private struct xdg_toplevel_listener const sf_os_wayland_xdg_toplevel_listener = {
    sf_os_wayland_xdg_toplevel_configure,
    sf_os_wayland_xdg_toplevel_close,
};

sf_private void sf_os_wayland_decoration_configure(void *data, struct zxdg_toplevel_decoration_v1 *decoration, u32 mode) {
	SF_UNUSED(data);
	SF_UNUSED(decoration);
	SF_UNUSED(mode);
}

sf_private struct zxdg_toplevel_decoration_v1_listener const sf_os_wayland_decoration_listener = {
    sf_os_wayland_decoration_configure,
};

sf_private void sf_os_wayland_release(void) {
	if (sf_os_wayland.decoration_manager)
		zxdg_decoration_manager_v1_destroy(sf_os_wayland.decoration_manager);

	if (sf_os_wayland.wm_base)
		xdg_wm_base_destroy(sf_os_wayland.wm_base);

	if (sf_os_wayland.compositor)
		wl_compositor_destroy(sf_os_wayland.compositor);

	if (sf_os_wayland.registry)
		wl_registry_destroy(sf_os_wayland.registry);

	if (sf_os_wayland.display)
		wl_display_disconnect(sf_os_wayland.display);

	sf_os_wayland.decoration_manager = NULL;
	sf_os_wayland.wm_base = NULL;
	sf_os_wayland.compositor = NULL;
	sf_os_wayland.registry = NULL;
	sf_os_wayland.display = NULL;
	sf_os_wayland.initialized = SF_FALSE;
	sf_os_wayland.quit_requested = SF_FALSE;
}

sf_public sf_bool sf_os_init(void) {
	if (sf_os_wayland.initialized)
		return SF_TRUE;

	sf_os_wayland.display = wl_display_connect(NULL);
	if (!sf_os_wayland.display)
		return SF_FALSE;

	sf_os_wayland.registry = wl_display_get_registry(sf_os_wayland.display);
	if (!sf_os_wayland.registry)
		goto error;

	if (wl_registry_add_listener(sf_os_wayland.registry, &sf_os_wayland_registry_listener, NULL) != 0)
		goto error;

	if (wl_display_roundtrip(sf_os_wayland.display) == -1)
		goto error;

	if (!sf_os_wayland.compositor || !sf_os_wayland.wm_base)
		goto error;

	sf_os_wayland.quit_requested = SF_FALSE;
	sf_os_wayland.initialized = SF_TRUE;

	return SF_TRUE;

error:
	sf_os_wayland_release();
	return SF_FALSE;
}

sf_public void sf_os_shutdown(void) {
	if (!sf_os_wayland.initialized)
		return;

	sf_os_wayland_release();
}

sf_public struct sf_os_window *sf_os_create_window(struct sf_arena *arena, u32 width, u32 height, struct sf_string title) {
	struct sf_os_window *window = NULL;
	struct sf_string null_terminated_title = {0};

	if (!sf_os_wayland.initialized || !arena || !width || !height)
		return NULL;

	window = sf_arena_allocate(arena, sizeof(*window));
	if (!window)
		return NULL;

	window->width = width;
	window->height = height;

	window->surface = wl_compositor_create_surface(sf_os_wayland.compositor);
	if (!window->surface)
		goto error;

	window->xdg_surface = xdg_wm_base_get_xdg_surface(sf_os_wayland.wm_base, window->surface);
	if (!window->xdg_surface)
		goto error;

	if (xdg_surface_add_listener(window->xdg_surface, &sf_os_wayland_xdg_surface_listener, window) != 0)
		goto error;

	window->xdg_toplevel = xdg_surface_get_toplevel(window->xdg_surface);
	if (!window->xdg_toplevel)
		goto error;

	if (xdg_toplevel_add_listener(window->xdg_toplevel, &sf_os_wayland_xdg_toplevel_listener, window) != 0)
		goto error;

	if (title.data && title.size) {
		null_terminated_title = sf_string_null_terminate(arena, title);
		if (null_terminated_title.data)
			xdg_toplevel_set_title(window->xdg_toplevel, null_terminated_title.data);
	}

	// Compositors without xdg-decoration (e.g. GNOME) show no title bar.
	if (sf_os_wayland.decoration_manager) {
		window->decoration = zxdg_decoration_manager_v1_get_toplevel_decoration(sf_os_wayland.decoration_manager, window->xdg_toplevel);
		if (window->decoration) {
			zxdg_toplevel_decoration_v1_add_listener(window->decoration, &sf_os_wayland_decoration_listener, window);
			zxdg_toplevel_decoration_v1_set_mode(window->decoration, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
		}
	}

	// The first commit carries no buffer; the surface is mapped once Vulkan presents.
	wl_surface_commit(window->surface);

	while (!window->configured)
		if (wl_display_dispatch(sf_os_wayland.display) == -1)
			goto error;

	return window;

error:
	sf_os_destroy_window(window);
	return NULL;
}

sf_public void sf_os_destroy_window(struct sf_os_window *window) {
	if (!window)
		return;

	if (window->decoration) {
		zxdg_toplevel_decoration_v1_destroy(window->decoration);
		window->decoration = NULL;
	}

	if (window->xdg_toplevel) {
		xdg_toplevel_destroy(window->xdg_toplevel);
		window->xdg_toplevel = NULL;
	}

	if (window->xdg_surface) {
		xdg_surface_destroy(window->xdg_surface);
		window->xdg_surface = NULL;
	}

	if (window->surface) {
		wl_surface_destroy(window->surface);
		window->surface = NULL;
	}

	if (sf_os_wayland.display)
		wl_display_flush(sf_os_wayland.display);
}

sf_public void sf_os_process_events(struct sf_os_window *window) {
	struct wl_display *display = sf_os_wayland.display;
	struct pollfd fd = {0};

	SF_UNUSED(window);

	if (!sf_os_wayland.initialized)
		return;

	while (wl_display_prepare_read(display) != 0)
		if (wl_display_dispatch_pending(display) == -1)
			goto error;

	if (wl_display_flush(display) == -1 && errno != EAGAIN) {
		wl_display_cancel_read(display);
		goto error;
	}

	fd.fd = wl_display_get_fd(display);
	fd.events = POLLIN;

	if (poll(&fd, 1, 0) > 0 && (fd.revents & POLLIN)) {
		if (wl_display_read_events(display) == -1)
			goto error;
	} else {
		wl_display_cancel_read(display);
	}

	if (wl_display_dispatch_pending(display) == -1)
		goto error;

	return;

error:
	sf_os_wayland.quit_requested = SF_TRUE;
}

sf_public sf_bool sf_os_window_should_close(struct sf_os_window *window) {
	if (!window)
		return SF_TRUE;

	return window->should_close || sf_os_wayland.quit_requested;
}

sf_public void sf_os_window_get_size(struct sf_os_window *window, u32 *width, u32 *height) {
	if (!window) {
		if (width)
			*width = 0;
		if (height)
			*height = 0;
		return;
	}

	if (width)
		*width = window->width;
	if (height)
		*height = window->height;
}

sf_public char const **sf_os_get_required_vulkan_instance_extensions(u32 *count) {
	sf_local_persist char const *extensions[] = {
	    VK_KHR_SURFACE_EXTENSION_NAME,
	    VK_KHR_WAYLAND_SURFACE_EXTENSION_NAME,
	};

	if (count)
		*count = SF_SIZE(extensions);

	return extensions;
}

sf_public VkResult sf_os_create_vulkan_surface(struct sf_os_window *window, VkInstance instance, VkAllocationCallbacks const *allocation_callbacks, VkSurfaceKHR *surface) {
	PFN_vkCreateWaylandSurfaceKHR create_wayland_surface = NULL;
	VkWaylandSurfaceCreateInfoKHR info = {0};

	if (!window || !window->surface || !sf_os_wayland.display || !instance || !surface)
		return VK_ERROR_INITIALIZATION_FAILED;

	create_wayland_surface = (PFN_vkCreateWaylandSurfaceKHR)vkGetInstanceProcAddr(instance, "vkCreateWaylandSurfaceKHR");
	if (!create_wayland_surface)
		return VK_ERROR_EXTENSION_NOT_PRESENT;

	info.sType = VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR;
	info.display = sf_os_wayland.display;
	info.surface = window->surface;

	return create_wayland_surface(instance, &info, allocation_callbacks, surface);
}

sf_private void sf_os_init_graphics_surface(void *data, struct sf_graphics_device *device) {
	struct sf_os_window *window = (struct sf_os_window *)data;

	if (!window || !device || !device->vk.instance)
		return;

	if (VK_SUCCESS != sf_os_create_vulkan_surface(window, device->vk.instance, device->vk.allocation_callbacks, &device->vk.surface))
		device->vk.surface = VK_NULL_HANDLE;
}

sf_private void sf_os_request_surface_dimension(void *data, u32 *width, u32 *height) {
	struct sf_os_window *window = (struct sf_os_window *)data;

	if (!window)
		return;

	sf_os_window_get_size(window, width, height);
}

sf_public void sf_os_fill_graphics_context_create_info(struct sf_arena *arena, struct sf_os_window *window, struct sf_graphics_context_create_info *info) {
	u32 base_instance_extension_count = 0;
	char const **base_instance_extensions = NULL;

	u32 required_instance_extension_count = 0;

	sf_local_persist char const *validation_layers[] = {"VK_LAYER_KHRONOS_validation"};
	sf_local_persist char const *device_extensions[] = {
	    VK_KHR_SWAPCHAIN_EXTENSION_NAME
	};

	if (!arena || !window || !info)
		return;

	info->buffering_count = 2;
	info->device_info.application_name = SF_STRING("test sf application!");
	info->device_info.plataform_data = window;
	info->device_info.create_surface = sf_os_init_graphics_surface;
	info->device_info.request_surface_dimensions = sf_os_request_surface_dimension;
	info->device_info.vk.request_enable_validation_layers = SF_TRUE;
	
	info->swapchain_info.requested_image_count = 3;
	info->swapchain_info.requested_enable_vsync = SF_TRUE;
	info->swapchain_info.sample_count = SF_GRAPHICS_SAMPLE_COUNT_1;
	info->swapchain_info.color_clear_value.type = SF_GRAPHICS_CLEAR_VALUE_TYPE_COLOR;
	info->swapchain_info.color_clear_value.data.rgba.r = 1.0F;
	info->swapchain_info.color_clear_value.data.rgba.g = 0.0F;
	info->swapchain_info.color_clear_value.data.rgba.b = 0.0F;
	info->swapchain_info.color_clear_value.data.rgba.a = 1.0F;

	info->swapchain_info.depth_stencil_clear_value.type = SF_GRAPHICS_CLEAR_VALUE_TYPE_DEPTH_STENCIL;
	info->swapchain_info.depth_stencil_clear_value.data.depth_stencil.depth = 1.0F;
	info->swapchain_info.depth_stencil_clear_value.data.depth_stencil.stencil = 0.0F;

	base_instance_extensions = sf_os_get_required_vulkan_instance_extensions(&base_instance_extension_count);

	required_instance_extension_count = base_instance_extension_count + 1;
	info->device_info.vk.instance_extensions = sf_arena_allocate(arena, (required_instance_extension_count) * sizeof(char const *));
	if (info->device_info.vk.instance_extensions) {
		u32 i = 0;
		info->device_info.vk.instance_extension_count = required_instance_extension_count;

		for (i = 0; i < base_instance_extension_count; ++i)
			info->device_info.vk.instance_extensions[i] = base_instance_extensions[i];

		info->device_info.vk.instance_extensions[base_instance_extension_count + 0] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
	}

	info->device_info.vk.instance_layer_count = SF_SIZE(validation_layers);
	info->device_info.vk.instance_layers = validation_layers;

	info->device_info.vk.device_extension_count = SF_SIZE(device_extensions);
	info->device_info.vk.device_extensions = device_extensions;
}
