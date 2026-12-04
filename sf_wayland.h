#ifndef SF_WAYLAND_H
#define SF_WAYLAND_H

// The Wayland headers (including the wayland-scanner output) use `static inline`,
// which C90 lacks; GCC and Clang accept the __inline__ spelling.
#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 199901L
#define inline __inline__
#endif

#include <wayland-client.h>
#include "xdg-shell-client-protocol.h"
#include "xdg-decoration-unstable-v1-client-protocol.h"

#define VK_USE_PLATFORM_WAYLAND_KHR
#include "sf_vulkan.h"

struct sf_os_window {
	struct wl_surface *surface;
	struct xdg_surface *xdg_surface;
	struct xdg_toplevel *xdg_toplevel;
	struct zxdg_toplevel_decoration_v1 *decoration;
	u32 width;
	u32 height;
	u32 pending_width;
	u32 pending_height;
	sf_bool configured;
	sf_bool should_close;
};

struct sf_os_wayland_state {
	struct wl_display *display;
	struct wl_registry *registry;
	struct wl_compositor *compositor;
	struct xdg_wm_base *wm_base;
	struct zxdg_decoration_manager_v1 *decoration_manager;
	sf_bool initialized;
	sf_bool quit_requested;
};

#endif
