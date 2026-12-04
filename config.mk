# sf build configuration. Uncomment the section for your platform.

VKINC = -I${VULKAN_SDK}/include
VKLIBS = -L${VULKAN_SDK}/lib -lvulkan

# macOS (Cocoa)
PLATFORMOBJ = sf_cocoa.o
PLATFORMLIBS = -Wl,-rpath,${VULKAN_SDK}/lib -framework Cocoa -framework QuartzCore
# GLSLANG = ${VULKAN_SDK}/bin/glslangValidator

# Linux (Wayland)
#PLATFORMOBJ = sf_wayland.o xdg-shell-protocol.o xdg-decoration-unstable-v1-protocol.o
#PLATFORMINC = `pkg-config --cflags wayland-client`
#PLATFORMLIBS = `pkg-config --libs wayland-client`
#WAYLAND_SCANNER = `pkg-config --variable=wayland_scanner wayland-scanner`
#WAYLAND_PROTOCOLS = `pkg-config --variable=pkgdatadir wayland-protocols`

GLSLANG = glslangValidator

# includes and libs
INCS = -I. -Ivendor/stb ${VKINC} ${PLATFORMINC}
LIBS = ${VKLIBS} ${PLATFORMLIBS}

# flags
CFLAGS = -std=c90 -pedantic-errors -Wall -Wextra -Wshadow -Wvla -Wno-comment -Wno-long-long -g -DSF_VULKAN_ENABLE_VALIDATOIN_LAYERS ${INCS}
VENDORCFLAGS = -std=c99 -w -g ${INCS}
LDFLAGS = ${LIBS}

# compiler
CC = cc
