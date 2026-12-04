#include "sf.h"

#include <stdio.h>

#include <stb_image.h>

sf_private u64 sf_u64_align(u64 value, u64 alignment) {
	return (value + alignment - 1) & ~(alignment - 1);
}

sf_public void *sf_arena_allocate(struct sf_arena *arena, u64 size) {
	sf_byte *memory = NULL;
	u64 i = 0;
	u64 required_size = 0;

	if (!arena || !size)
		return NULL;

	if (size > arena->capacity - arena->position)
		return NULL;

	required_size = arena->position + size;

	memory = &arena->data[arena->position];
	if (arena->alignment)
		arena->position = sf_u64_align(required_size, arena->alignment);
	else
		arena->position = required_size;

	for (i = 0; i < size; ++i)
		memory[i] = 0x0;

	return memory;
}

sf_public void sf_arena_scratch(struct sf_arena *arena, u64 capacity, struct sf_arena *out) {
	out->position = 0;

	out->data = sf_arena_allocate(arena, capacity);
	if (out->data) {
		out->alignment = arena->alignment;
		out->capacity = capacity;
	} else {
		out->alignment = 0;
		out->capacity = 0;
	}
}

sf_public void sf_arena_clear(struct sf_arena *arena) {
	arena->position = 0;
}

sf_private u64 sf_non_literal_string_size(char const *non_literal, u64 max_size) {
	u64 i = 0;

	if (!non_literal)
		return 0;

	for (i = 0; i < max_size; ++i)
		if ('\0' == non_literal[i])
			return i;

	return max_size;
}

sf_public struct sf_string sf_string_from_non_literal(char const *non_literal, u64 max_size) {
	struct sf_string result = {0};

	result.data = non_literal;
	result.size = sf_non_literal_string_size(non_literal, max_size);

	return result;
}

sf_public sf_bool sf_string_compare(struct sf_string lhs, struct sf_string rhs, u64 max_size) {
	u64 i = 0;

	if (lhs.size != rhs.size)
		return SF_FALSE;

	for (i = 0; i < SF_MIN(lhs.size, max_size); ++i)
		if (lhs.data[i] != rhs.data[i])
			return SF_FALSE;

	return SF_TRUE;
}

sf_public struct sf_string sf_string_clone(struct sf_arena *arena, struct sf_string s) {
	char *data = NULL;
	struct sf_string result = {0};

	if (!arena || !s.size || !s.data)
		return result;

	data = sf_arena_allocate(arena, s.size);
	if (!data)
		return result;

	SF_MEMORY_COPY(data, s.data, s.size);

	result.size = s.size;
	result.data = data;

	return result;
}

sf_public struct sf_string sf_string_null_terminate(struct sf_arena *arena, struct sf_string s) {
	char *data = NULL;
	struct sf_string result = {0};

	if (!arena || !s.size || !s.data)
		return result;

	data = sf_arena_allocate(arena, s.size + 1);
	if (!data)
		return result;


	SF_MEMORY_COPY(data, s.data, s.size);
	data[s.size] = '\0';

	result.size = s.size;
	result.data = data;

	return result;
}

sf_public struct sf_string sf_string_from_literal(char const *str, u64 size) {
	struct sf_string result = {0};

	result.data = str;
	result.size = size;

	return result;
}

sf_public sf_bool sf_os_is_path_separator(char c) {
#if SF_ENV_OS_WINDOWS
	return c == '/' || c == '\\';
#else
	return c == '/';
#endif
}

sf_private struct sf_string sf_os_path_to_local(struct sf_arena *arena, struct sf_string path) {
#if SF_ENV_OS_WINDOWS
	u32 i = 0;
	struct sf_string result = {0};
	unsigned char *data = sf_arena_allocate(arena, path.size);
	
	if (!data)
		return result;

	for (i = 0; i < path.size; ++i) {
		data[i] = path.data[i] == '/' ? '\\' : path.data[i];
	}

	result.data = data;
	result.size = path.size;

	return result;
#else
	SF_UNUSED(arena);
	return path;
#endif

}


sf_public struct sf_string sf_os_load_file_into_string(struct sf_arena *arena, struct sf_string path) {
	FILE *file = NULL;
	long file_size = 0;
	char *data = NULL;
	struct sf_string result = {0};
	struct sf_string null_terminated_path = {0};

	if (!arena || !path.data || !path.size)
		return result;

	null_terminated_path = sf_string_null_terminate(arena, sf_os_path_to_local(arena, path));
	if (!null_terminated_path.data || !null_terminated_path.size)
		return result;

	file = fopen(null_terminated_path.data, "rb");
	if (!file)
		return result;

	if (fseek(file, 0, SEEK_END) != 0)
		goto cleanup;

	file_size = ftell(file);
	if (file_size <= 0)
		goto cleanup;

	if (fseek(file, 0, SEEK_SET) != 0)
		goto cleanup;

	data = sf_arena_allocate(arena, (u64)file_size + 1);
	if (!data)
		goto cleanup;

	if (fread(data, sizeof(*data), (size_t)file_size, file) != (size_t)file_size)
		goto cleanup;

	data[file_size] = '\0';

	result.size = (u64)file_size;
	result.data = data;

cleanup:
	if (file)
		fclose(file);

	return result;
}

sf_public void *sf_image_load_from_file(struct sf_arena *arena, struct sf_string path, u32 *width, u32 *height, enum sf_graphics_format *format) {
	struct sf_string null_terminated_path = {0};
	int loaded_width = 0;
	int loaded_height = 0;
	int original_channels = 0;
	stbi_uc *data = NULL;

	if (!arena || !path.data || !path.size || !width || !height || !format)
		return NULL;

	*width = 0;
	*height = 0;
	*format = SF_GRAPHICS_FORMAT_UNDEFINED;

	null_terminated_path = sf_string_null_terminate(arena, path);
	if (!null_terminated_path.data)
		return NULL;

	data =  stbi_load(null_terminated_path.data, &loaded_width, &loaded_height, &original_channels, 4);
	if (!data)
		return NULL;

	*width = (u32)loaded_width;
	*height = (u32)loaded_height;
	*format = SF_GRAPHICS_FORMAT_R8G8B8A8_SRGB;

	return data;
}

sf_public void sf_image_free(void *image_data) {
	stbi_image_free(image_data);
}

