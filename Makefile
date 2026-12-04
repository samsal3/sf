# sf - see config.mk for platform and build options

include config.mk

SRC = main.c sf.c sf_vulkan.c
OBJ = ${SRC:.c=.o} stb_image.o ${PLATFORMOBJ}
SHADERS = glsl/triangle.vert.spv glsl/triangle.frag.spv

all: options sf_main ${SHADERS}

options:
	@echo sf build options:
	@echo "CFLAGS   = ${CFLAGS}"
	@echo "LDFLAGS  = ${LDFLAGS}"
	@echo "CC       = ${CC}"

.SUFFIXES: .m

.c.o:
	${CC} -c ${CFLAGS} $<

.m.o:
	${CC} -c ${CFLAGS} -x objective-c -fno-objc-arc $<

${OBJ}: config.mk sf.h sf_vulkan.h

sf_cocoa.o: sf_cocoa.h
sf_wayland.o: sf_wayland.h xdg-shell-client-protocol.h xdg-decoration-unstable-v1-client-protocol.h

stb_image.o: vendor/stb/stb_image.c
	${CC} -c ${VENDORCFLAGS} vendor/stb/stb_image.c

xdg-shell-client-protocol.h:
	${WAYLAND_SCANNER} client-header ${WAYLAND_PROTOCOLS}/stable/xdg-shell/xdg-shell.xml $@

xdg-shell-protocol.c:
	${WAYLAND_SCANNER} private-code ${WAYLAND_PROTOCOLS}/stable/xdg-shell/xdg-shell.xml $@

xdg-shell-protocol.o: xdg-shell-protocol.c
	${CC} -c ${VENDORCFLAGS} xdg-shell-protocol.c

xdg-decoration-unstable-v1-client-protocol.h:
	${WAYLAND_SCANNER} client-header ${WAYLAND_PROTOCOLS}/unstable/xdg-decoration/xdg-decoration-unstable-v1.xml $@

xdg-decoration-unstable-v1-protocol.c:
	${WAYLAND_SCANNER} private-code ${WAYLAND_PROTOCOLS}/unstable/xdg-decoration/xdg-decoration-unstable-v1.xml $@

xdg-decoration-unstable-v1-protocol.o: xdg-decoration-unstable-v1-protocol.c
	${CC} -c ${VENDORCFLAGS} xdg-decoration-unstable-v1-protocol.c

sf_main: ${OBJ}
	${CC} -o $@ ${OBJ} ${LDFLAGS}

glsl/triangle.vert.spv: glsl/triangle.vert
	${GLSLANG} -V glsl/triangle.vert -o $@

glsl/triangle.frag.spv: glsl/triangle.frag
	${GLSLANG} -V glsl/triangle.frag -o $@

clean:
	rm -f sf_main *.o ${SHADERS} xdg-*-protocol.c xdg-*-client-protocol.h

.PHONY: all options clean
