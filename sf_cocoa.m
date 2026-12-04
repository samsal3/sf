#if __has_feature(objc_arc)
#error "sf_cocoa.m must be compiled with -fno-objc-arc"
#endif

#include "sf_cocoa.h"

sf_private sf_bool sf_os_cocoa_initialized = SF_FALSE;
sf_private sf_bool sf_os_cocoa_quit_requested = SF_FALSE;
sf_private id sf_os_cocoa_app_delegate = nil;

@implementation sf_os_app_delegate
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender {
	(void)sender;
	sf_os_cocoa_quit_requested = SF_TRUE;
	return NSTerminateCancel;
}
@end

@implementation sf_os_window_delegate
- (instancetype)init_with_window:(struct sf_os_window *)initial_window {
	self = [super init];
	if (self)
		window = initial_window;
	return self;
}

- (BOOL)windowShouldClose:(NSWindow *)sender {
	(void)sender;
	window->should_close = SF_TRUE;
	return NO;
}

- (void)windowDidChangeBackingProperties:(NSNotification *)notification {
	(void)notification;
	window->metal_layer.contentsScale = window->ns_window.backingScaleFactor;
}
@end

@implementation sf_os_content_view
- (BOOL)acceptsFirstResponder {
	return YES;
}

- (BOOL)wantsUpdateLayer {
	return YES;
}

- (void)keyDown:(NSEvent *)event {
	(void)event;
}
@end

sf_private void sf_os_cocoa_create_menu_bar(void) {
	NSMenu *menu_bar = [[NSMenu alloc] init];
	NSMenuItem *app_menu_item = [[NSMenuItem alloc] init];
	NSMenu *app_menu = [[NSMenu alloc] init];
	NSString *app_name = [[NSProcessInfo processInfo] processName];
	NSString *quit_title = [@"Quit " stringByAppendingString:app_name];

	[app_menu addItemWithTitle:quit_title action:@selector(terminate:) keyEquivalent:@"q"];
	[app_menu_item setSubmenu:app_menu];
	[menu_bar addItem:app_menu_item];
	[NSApp setMainMenu:menu_bar];

	[app_menu release];
	[app_menu_item release];
	[menu_bar release];
}

sf_public sf_bool sf_os_init(void) {
	NSAutoreleasePool *pool = nil;

	if (sf_os_cocoa_initialized)
		return SF_TRUE;

	pool = [[NSAutoreleasePool alloc] init];

	[NSApplication sharedApplication];
	[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];

	sf_os_cocoa_app_delegate = [[sf_os_app_delegate alloc] init];
	[NSApp setDelegate:sf_os_cocoa_app_delegate];

	sf_os_cocoa_create_menu_bar();

	[NSApp finishLaunching];

	if (@available(macOS 14.0, *))
		[NSApp activate];
	else
		[NSApp activateIgnoringOtherApps:YES];

	sf_os_cocoa_quit_requested = SF_FALSE;
	sf_os_cocoa_initialized = SF_TRUE;

	[pool drain];
	return SF_TRUE;
}

sf_public void sf_os_shutdown(void) {
	NSAutoreleasePool *pool = nil;

	if (!sf_os_cocoa_initialized)
		return;

	pool = [[NSAutoreleasePool alloc] init];

	[NSApp setDelegate:nil];
	[sf_os_cocoa_app_delegate release];
	sf_os_cocoa_app_delegate = nil;
	sf_os_cocoa_initialized = SF_FALSE;

	[pool drain];
}

sf_public struct sf_os_window *sf_os_create_window(struct sf_arena *arena, u32 width, u32 height, struct sf_string title) {
	NSAutoreleasePool *pool = nil;
	struct sf_os_window *window = NULL;
	NSWindowStyleMask style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
	NSString *ns_title = nil;

	if (!sf_os_cocoa_initialized || !arena || !width || !height)
		return NULL;

	window = sf_arena_allocate(arena, sizeof(*window));
	if (!window)
		return NULL;

	pool = [[NSAutoreleasePool alloc] init];

	window->ns_window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, width, height) styleMask:style backing:NSBackingStoreBuffered defer:NO];
	if (!window->ns_window)
		goto error;

	window->ns_delegate = [[sf_os_window_delegate alloc] init_with_window:window];
	window->ns_view = [[sf_os_content_view alloc] initWithFrame:NSMakeRect(0, 0, width, height)];
	window->metal_layer = [[CAMetalLayer alloc] init];
	if (!window->ns_delegate || !window->ns_view || !window->metal_layer)
		goto error;

	window->metal_layer.contentsScale = window->ns_window.backingScaleFactor;
	[window->ns_view setLayer:window->metal_layer];
	[window->ns_view setWantsLayer:YES];

	[window->ns_window setReleasedWhenClosed:NO];
	[window->ns_window setDelegate:window->ns_delegate];
	[window->ns_window setContentView:window->ns_view];
	[window->ns_window makeFirstResponder:window->ns_view];
	[window->ns_window setAcceptsMouseMovedEvents:YES];
	[window->ns_window setRestorable:NO];

	if (title.data && title.size) {
		ns_title = [[NSString alloc] initWithBytes:title.data length:(NSUInteger)title.size encoding:NSUTF8StringEncoding];
		if (ns_title) {
			[window->ns_window setTitle:ns_title];
			[ns_title release];
		}
	}

	[window->ns_window center];
	[window->ns_window makeKeyAndOrderFront:nil];

	[pool drain];
	return window;

error:
	[pool drain];
	sf_os_destroy_window(window);
	return NULL;
}

sf_public void sf_os_destroy_window(struct sf_os_window *window) {
	NSAutoreleasePool *pool = nil;

	if (!window)
		return;

	pool = [[NSAutoreleasePool alloc] init];

	if (window->ns_window) {
		[window->ns_window setDelegate:nil];
		[window->ns_window orderOut:nil];
		[window->ns_window close];
		[window->ns_window release];
		window->ns_window = nil;
	}

	[window->ns_delegate release];
	window->ns_delegate = nil;

	[window->ns_view release];
	window->ns_view = nil;

	[window->metal_layer release];
	window->metal_layer = nil;

	[pool drain];
}

sf_public void sf_os_process_events(struct sf_os_window *window) {
	NSAutoreleasePool *pool = nil;
	NSEvent *event = nil;

	SF_UNUSED(window);

	if (!sf_os_cocoa_initialized)
		return;

	pool = [[NSAutoreleasePool alloc] init];

	for (;;) {
		event = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate distantPast] inMode:NSDefaultRunLoopMode dequeue:YES];
		if (!event)
			break;

		[NSApp sendEvent:event];
	}

	[pool drain];
}

sf_public sf_bool sf_os_window_should_close(struct sf_os_window *window) {
	if (!window)
		return SF_TRUE;

	return window->should_close || sf_os_cocoa_quit_requested;
}

sf_public void sf_os_window_get_size(struct sf_os_window *window, u32 *width, u32 *height) {
	NSRect backing = NSZeroRect;

	if (!window || !window->ns_view) {
		if (width)
			*width = 0;
		if (height)
			*height = 0;
		return;
	}

	backing = [window->ns_view convertRectToBacking:[window->ns_view bounds]];

	if (width)
		*width = (u32)backing.size.width;
	if (height)
		*height = (u32)backing.size.height;
}

sf_public char const **sf_os_get_required_vulkan_instance_extensions(u32 *count) {
	sf_local_persist char const *extensions[] = {
	    VK_KHR_SURFACE_EXTENSION_NAME,
	    VK_EXT_METAL_SURFACE_EXTENSION_NAME,
	};

	if (count)
		*count = SF_SIZE(extensions);

	return extensions;
}

sf_public VkResult sf_os_create_vulkan_surface(struct sf_os_window *window, VkInstance instance, VkAllocationCallbacks const *allocation_callbacks, VkSurfaceKHR *surface) {
	PFN_vkCreateMetalSurfaceEXT create_metal_surface = NULL;
	VkMetalSurfaceCreateInfoEXT info = {0};

	if (!window || !window->metal_layer || !instance || !surface)
		return VK_ERROR_INITIALIZATION_FAILED;

	create_metal_surface = (PFN_vkCreateMetalSurfaceEXT)vkGetInstanceProcAddr(instance, "vkCreateMetalSurfaceEXT");
	if (!create_metal_surface)
		return VK_ERROR_EXTENSION_NOT_PRESENT;

	info.sType = VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT;
	info.pLayer = window->metal_layer;

	return create_metal_surface(instance, &info, allocation_callbacks, surface);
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
	    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
	    "VK_KHR_portability_subset"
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

	required_instance_extension_count = base_instance_extension_count + 3;
	info->device_info.vk.instance_extensions = sf_arena_allocate(arena, (required_instance_extension_count) * sizeof(char const *));
	if (info->device_info.vk.instance_extensions) {
		u32 i = 0;
		info->device_info.vk.instance_extension_count = required_instance_extension_count;

		for (i = 0; i < base_instance_extension_count; ++i)
			info->device_info.vk.instance_extensions[i] = base_instance_extensions[i];

		info->device_info.vk.instance_extensions[base_instance_extension_count + 0] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
		info->device_info.vk.instance_extensions[base_instance_extension_count + 1] = "VK_KHR_portability_enumeration";
		info->device_info.vk.instance_extensions[base_instance_extension_count + 2] = "VK_KHR_get_physical_device_properties2";
	}

	info->device_info.vk.instance_layer_count = SF_SIZE(validation_layers);
	info->device_info.vk.instance_layers = validation_layers;

	info->device_info.vk.device_extension_count = SF_SIZE(device_extensions);
	info->device_info.vk.device_extensions = device_extensions;
}
