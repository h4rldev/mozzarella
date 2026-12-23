/***********************************/

#include <stdio.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/error.h>
#include <mozzarella/file.h>
#include <mozzarella/types.h>

/***********************************/

b32 mozzarella_decode_file(arena_t *arena, const cstr *path,
                           mozzarella_image_t *out, string *err) {
  if (!out) {
    mozzarella_error_set(err, "output image is null");
    return false;
  }

  *out = (mozzarella_image_t){0};

  if (!arena) {
    mozzarella_error_set(err, "arena is null");
    return false;
  }

  if (!path) {
    mozzarella_error_set(err, "file path is null");
    return false;
  }

  FILE *file = fopen(path, "rb");
  if (!file) {
    mozzarella_error_set(err, "could not open file");
    return false;
  }

  if (fseek(file, 0, SEEK_END) != 0) {
    fclose(file);
    mozzarella_error_set(err, "could not seek file");
    return false;
  }

  long end = ftell(file);
  if (end < 0) {
    fclose(file);
    mozzarella_error_set(err, "could not size file");
    return false;
  }

  if (fseek(file, 0, SEEK_SET) != 0) {
    fclose(file);
    mozzarella_error_set(err, "could not rewind file");
    return false;
  }

  u64 size = (u64)end;
  if (size == 0) {
    fclose(file);
    mozzarella_error_set(err, "file is empty");
    return false;
  }

  arena_t *scratch = arena_new(size + KiB(4), KiB(4));
  u8 *buffer = arena_alloc(scratch, u8, size);

  size_t read_size = fread(buffer, 1, (size_t)size, file);
  if (read_size != (size_t)size) {
    arena_free(scratch);
    fclose(file);
    mozzarella_error_set(err, "could not read file");
    return false;
  }

  fclose(file);

  b32 ok = mozzarella_decode(arena, buffer, size, out, err);
  arena_free(scratch);
  return ok;
}
