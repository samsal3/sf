#include "sf_win32.h"

#define SF_OS_WIN32_CLASS_NAME L"sf_os_window_class"
#define SF_OS_WIN32_WM_DPICHANGED 0x02E0
#define SF_OS_WIN32_DEFAULT_DPI 96

sf_private sf_bool sf_os_win32_initialized = SF_FALSE;
sf_private sf_bool sf_os_win32_quit_requested = SF_FALSE;
sf_private HINSTANCE sf_os_win32_instance = NULL;

sf_private void sf_os_win32_enable_dpi_awareness(void) {
	HMODULE user32 = GetModuleHandleW(L"user32.dll");
	sf_os_win32_set_process_dpi_awareness_context_fn set_context = NULL;
	sf_os_win32_set_process_dpi_aware_fn set_aware = NULL;

	if (!user32)
		return;

	// DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 == (HANDLE)-4, Windows 10 1703+.
	set_context = (sf_os_win32_set_process_dpi_awareness_context_fn)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
	if (set_context && set_context((HANDLE)(LONG_PTR)-4))
		return;

	set_aware = (sf_os_win32_set_process_dpi_aware_fn)GetProcAddress(user32, "SetProcessDPIAware");
	if (set_aware)
		set_aware();
}

sf_private int sf_os_win32_get_system_dpi(void) {
	HDC dc = GetDC(NULL);
	int dpi = SF_OS_WIN32_DEFAULT_DPI;

	if (dc) {
		dpi = GetDeviceCaps(dc, LOGPIXELSX);
		ReleaseDC(NULL, dc);
	}

	return dpi > 0 ? dpi : SF_OS_WIN32_DEFAULT_DPI;
}

sf_private WCHAR *sf_os_win32_utf8_to_wide(struct sf_arena *arena, struct sf_string s) {
	int count = 0;
	WCHAR *result = NULL;

	if (!arena || !s.data || !s.size || s.size > 0x7FFFFFFF)
		return NULL;

	count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data, (int)s.size, NULL, 0);
	if (count <= 0)
		return NULL;

	// The arena zeroes memory, so the extra element is the terminator.
	result = sf_arena_allocate(arena, ((u64)count + 1) * sizeof(*result));
	if (!result)
		return NULL;

	if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data, (int)s.size, result, count) != count)
		return NULL;

	return result;
}

sf_private LRESULT CALLBACK sf_os_win32_window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
	struct sf_os_window *window = (struct sf_os_window *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

	switch (message) {
	case WM_NCCREATE: {
		CREATESTRUCTW const *create = (CREATESTRUCTW const *)lparam;

		window = (struct sf_os_window *)create->lpCreateParams;
		SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)window);
		break;
	}

	case WM_NCDESTROY:
		SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
		break;

	case WM_CLOSE:
		if (window) {
			window->should_close = SF_TRUE;
			return 0;
		}
		break;

	case WM_SIZE:
		if (window) {
			window->width = (u32)LOWORD(lparam);
			window->height = (u32)HIWORD(lparam);
		}
		return 0;

	case WM_ERASEBKGND:
		return 1;

	case SF_OS_WIN32_WM_DPICHANGED: {
		RECT const *suggested = (RECT const *)lparam;

		if (suggested)
			SetWindowPos(hwnd, NULL, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
		return 0;
	}

	default:
		break;
	}

	return DefWindowProcW(hwnd, message, wparam, lparam);
}

sf_public sf_bool sf_os_init(void) {
	WNDCLASSEXW window_class = {0};

	if (sf_os_win32_initialized)
		return SF_TRUE;

	sf_os_win32_instance = GetModuleHandleW(NULL);
	if (!sf_os_win32_instance)
		return SF_FALSE;

	sf_os_win32_enable_dpi_awareness();

	window_class.cbSize = sizeof(window_class);
	window_class.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	window_class.lpfnWndProc = sf_os_win32_window_proc;
	window_class.hInstance = sf_os_win32_instance;
	window_class.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
	window_class.hIcon = LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION);
	window_class.lpszClassName = SF_OS_WIN32_CLASS_NAME;

	if (!RegisterClassExW(&window_class)) {
		sf_os_win32_instance = NULL;
		return SF_FALSE;
	}

	sf_os_win32_quit_requested = SF_FALSE;
	sf_os_win32_initialized = SF_TRUE;

	return SF_TRUE;
}

sf_public void sf_os_shutdown(void) {
	if (!sf_os_win32_initialized)
		return;

	UnregisterClassW(SF_OS_WIN32_CLASS_NAME, sf_os_win32_instance);
	sf_os_win32_instance = NULL;
	sf_os_win32_initialized = SF_FALSE;
}

sf_public struct sf_os_window *sf_os_create_window(struct sf_arena *arena, u32 width, u32 height, struct sf_string title) {
	struct sf_os_window *window = NULL;
	DWORD style = WS_OVERLAPPEDWINDOW;
	DWORD ex_style = WS_EX_APPWINDOW;
	WCHAR *wide_title = NULL;
	RECT rect = {0};
	RECT work_area = {0};
	int dpi = 0;
	int x = CW_USEDEFAULT;
	int y = CW_USEDEFAULT;

	if (!sf_os_win32_initialized || !arena || !width || !height || width > 0x7FFF || height > 0x7FFF)
		return NULL;

	window = sf_arena_allocate(arena, sizeof(*window));
	if (!window)
		return NULL;

	if (title.data && title.size)
		wide_title = sf_os_win32_utf8_to_wide(arena, title);

	// width and height are logical units, as on Cocoa; scale them to pixels.
	dpi = sf_os_win32_get_system_dpi();
	rect.right = MulDiv((int)width, dpi, SF_OS_WIN32_DEFAULT_DPI);
	rect.bottom = MulDiv((int)height, dpi, SF_OS_WIN32_DEFAULT_DPI);
	if (!AdjustWindowRectEx(&rect, style, FALSE, ex_style))
		goto error;

	if (SystemParametersInfoW(SPI_GETWORKAREA, 0, &work_area, 0)) {
		x = work_area.left + ((work_area.right - work_area.left) - (rect.right - rect.left)) / 2;
		y = work_area.top + ((work_area.bottom - work_area.top) - (rect.bottom - rect.top)) / 2;
		x = SF_MAX(x, work_area.left);
		y = SF_MAX(y, work_area.top);
	}

	window->hwnd = CreateWindowExW(ex_style, SF_OS_WIN32_CLASS_NAME, wide_title ? wide_title : L"", style, x, y, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, sf_os_win32_instance, window);
	if (!window->hwnd)
		goto error;

	ShowWindow(window->hwnd, SW_SHOW);
	SetForegroundWindow(window->hwnd);

	return window;

error:
	sf_os_destroy_window(window);
	return NULL;
}

sf_public void sf_os_destroy_window(struct sf_os_window *window) {
	if (!window)
		return;

	if (window->hwnd) {
		DestroyWindow(window->hwnd);
		window->hwnd = NULL;
	}
}

sf_public void sf_os_process_events(struct sf_os_window *window) {
	MSG message = {0};

	SF_UNUSED(window);

	if (!sf_os_win32_initialized)
		return;

	while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
		if (message.message == WM_QUIT) {
			sf_os_win32_quit_requested = SF_TRUE;
			continue;
		}

		TranslateMessage(&message);
		DispatchMessageW(&message);
	}
}

sf_public sf_bool sf_os_window_should_close(struct sf_os_window *window) {
	if (!window)
		return SF_TRUE;

	return window->should_close || sf_os_win32_quit_requested;
}

sf_public void sf_os_window_get_size(struct sf_os_window *window, u32 *width, u32 *height) {
	RECT client = {0};

	if (!window || !window->hwnd || !GetClientRect(window->hwnd, &client)) {
		if (width)
			*width = 0;
		if (height)
			*height = 0;
		return;
	}

	if (width)
		*width = (u32)(client.right - client.left);
	if (height)
		*height = (u32)(client.bottom - client.top);
}

sf_public char const **sf_os_get_required_vulkan_instance_extensions(u32 *count) {
	sf_local_persist char const *extensions[] = {
	    VK_KHR_SURFACE_EXTENSION_NAME,
	    VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
	};

	if (count)
		*count = SF_SIZE(extensions);

	return extensions;
}

sf_public VkResult sf_os_create_vulkan_surface(struct sf_os_window *window, VkInstance instance, VkAllocationCallbacks const *allocation_callbacks, VkSurfaceKHR *surface) {
	PFN_vkCreateWin32SurfaceKHR create_win32_surface = NULL;
	VkWin32SurfaceCreateInfoKHR info = {0};

	if (!window || !window->hwnd || !instance || !surface)
		return VK_ERROR_INITIALIZATION_FAILED;

	create_win32_surface = (PFN_vkCreateWin32SurfaceKHR)vkGetInstanceProcAddr(instance, "vkCreateWin32SurfaceKHR");
	if (!create_win32_surface)
		return VK_ERROR_EXTENSION_NOT_PRESENT;

	info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
	info.hinstance = sf_os_win32_instance;
	info.hwnd = window->hwnd;

	return create_win32_surface(instance, &info, allocation_callbacks, surface);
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
