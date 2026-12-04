#ifndef SF_WIN32_H
#define SF_WIN32_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#define VK_USE_PLATFORM_WIN32_KHR
#include "sf_vulkan.h"

struct sf_os_window {
	HWND hwnd;
	u32 width;
	u32 height;
	sf_bool should_close;
};

typedef BOOL(WINAPI *sf_os_win32_set_process_dpi_awareness_context_fn)(HANDLE context);
typedef BOOL(WINAPI *sf_os_win32_set_process_dpi_aware_fn)(void);

#endif
