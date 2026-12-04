#include "sf.h"

#include <stdlib.h>
#include <stdio.h>

int main(void) {
	struct sf_arena arena = {0};
	struct sf_os_window *window = NULL;
	struct sf_string title = {0};
	struct sf_string source = {0};
	struct sf_graphics_context_create_info info = {0};
	struct sf_graphics_context *context = NULL;
        struct sf_graphics_pipeline_create_info pipeline_info = {0};
        struct sf_graphics_pipeline *pipeline = NULL;

	struct sf_graphics_shader *vertex_shader = NULL;
	struct sf_graphics_shader *fragment_shader = NULL;

	arena.alignment = 16;
	arena.capacity = SF_MB(16);
	arena.data = malloc(SF_MB(16));

	if (!arena.data)
		return 0;

	if (!sf_os_init())
		goto error;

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
        
	pipeline_info.vertex_layout.stride = sizeof(struct sf_graphics_vertex_33);
	pipeline_info.vertex_layout.attribute_count = 2;
	pipeline_info.vertex_layout.attributes[0].format = SF_GRAPHICS_FORMAT_R32G32B32_SFLOAT;
	pipeline_info.vertex_layout.attributes[0].offset = SF_OFFSET_OF(struct sf_graphics_vertex_33, position) ;
	pipeline_info.vertex_layout.attributes[1].format = SF_GRAPHICS_FORMAT_R32G32B32_SFLOAT;
	pipeline_info.vertex_layout.attributes[1].offset = SF_OFFSET_OF(struct sf_graphics_vertex_33, color) ;
        pipeline_info.reference_render_target = NULL; // Use default render target
        pipeline_info.vertex_shader = vertex_shader;
        pipeline_info.fragment_shader = fragment_shader;
        pipeline = sf_graphics_create_pipeline(context, &pipeline_info);
        if (!pipeline)
                goto error;

	while (!sf_os_window_should_close(window)) {
                u32 *triangle_indices = NULL;
                struct sf_graphics_vertex_33 *triangle_vertices = NULL;

		sf_graphics_begin_frame(context);
                sf_graphics_command_bind_pipeline_to_current_frame(context, pipeline);

                triangle_indices = sf_graphics_command_allocate_and_bind_immediate_index_memory_to_current_frame(context, 3 * sizeof(*triangle_indices));
                if (triangle_indices) {
                        triangle_indices[0] = 0;
                        triangle_indices[1] = 2;
                        triangle_indices[2] = 1;
                }

                triangle_vertices = sf_graphics_command_allocate_and_bind_immediate_vertex_memory_to_current_frame(context, 3 * sizeof(*triangle_vertices));
                if (triangle_vertices) {
                       triangle_vertices[0].position[0] =  0.0f; 
                       triangle_vertices[0].position[1] = -0.5f; 
                       triangle_vertices[0].position[2] =  0.0f; 

                       triangle_vertices[0].color[0] =  0.0f; 
                       triangle_vertices[0].color[1] =  0.0f; 
                       triangle_vertices[0].color[2] =  0.0f; 

                       triangle_vertices[1].position[0] =  0.5F; 
                       triangle_vertices[1].position[1] =  0.5F; 
                       triangle_vertices[1].position[2] =  0.0F; 

                       triangle_vertices[1].color[0] =  0.0f; 
                       triangle_vertices[1].color[1] =  0.0f; 
                       triangle_vertices[1].color[2] =  0.0f; 
                       
                       triangle_vertices[2].position[0] =  -0.5F; 
                       triangle_vertices[2].position[1] =   0.5F; 
                       triangle_vertices[2].position[2] =   0.0F; 

                       triangle_vertices[2].color[0] =  0.0f; 
                       triangle_vertices[2].color[1] =  0.0f; 
                       triangle_vertices[2].color[2] =  0.0f; 
                }

                sf_graphics_command_draw_indexed(context, 3, 1, 0, 0, 0);

		sf_graphics_end_frame(context);
		sf_os_process_events(window);
	}

error:
        sf_graphics_destroy_pipeline(context, pipeline);
	sf_graphics_destroy_shader(context, fragment_shader);
	sf_graphics_destroy_shader(context, vertex_shader);
	sf_graphics_destroy_context(context);
	sf_os_destroy_window(window);
	sf_os_shutdown();
	free(arena.data);

        return 0;
}
