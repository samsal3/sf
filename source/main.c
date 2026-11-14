#include <sf_graphics.h>
#include <sf_os.h>

#include <stdlib.h>
#include <stdio.h>




int main(void) {
	struct sf_arena arena = {0};
	struct sf_os_window *window = NULL;
	struct sf_string title = {0};
	struct sf_string source = {0};
	struct sf_graphics_context_create_info info = {0};
	struct sf_graphics_context *context = NULL;

	struct sf_graphics_shader *vertex_shader = NULL;
	struct sf_graphics_shader *fragment_shader = NULL;

	arena.alignment = 16;
	arena.capacity = SF_MB(16);
	arena.data = malloc(SF_MB(16));

	if (!arena.data)
		return 0;

	window = sf_os_create_window(&arena, 800, 600, SF_STRING("sf_graphics test"));
	if (!window)
		goto error;

	sf_os_fill_graphics_context_create_info(&arena, window, &info);

	context = sf_graphics_create_context(&arena, &info);
	if (!context)
		goto error;

	vertex_shader = sf_graphics_create_shader_from_file(&arena, context, SF_STRING("shaders/triangle.vert.spv"));
	if (!vertex_shader)
		goto error;

	fragment_shader = sf_graphics_create_shader_from_file(&arena, context, SF_STRING("shaders/triangle.frag.spv"));
	if (!fragment_shader)
		goto error;

	while (!sf_os_window_should_close(window)) {
		sf_graphics_begin_frame(context);
		sf_graphics_end_frame(context);
		sf_os_process_events(window);
	}

error:
	sf_graphics_destroy_shader(context, fragment_shader);
	sf_graphics_destroy_shader(context, vertex_shader);
	sf_graphics_destroy_context(context);
	sf_os_destroy_window(window);
	free(arena.data);
}
