#ifndef SF_COCOA_H
#define SF_COCOA_H

#import <Cocoa/Cocoa.h>
#import <QuartzCore/CAMetalLayer.h>

#define VK_USE_PLATFORM_METAL_EXT
#include "sf_vulkan.h"

struct sf_os_window {
	NSWindow *ns_window;
	NSView *ns_view;
	CAMetalLayer *metal_layer;
	id ns_delegate;
	sf_bool should_close;
};

@interface sf_os_app_delegate : NSObject <NSApplicationDelegate>
@end

@interface sf_os_window_delegate : NSObject <NSWindowDelegate> {
	struct sf_os_window *window;
}
- (instancetype)init_with_window:(struct sf_os_window *)initial_window;
@end

@interface sf_os_content_view : NSView
@end

#endif
