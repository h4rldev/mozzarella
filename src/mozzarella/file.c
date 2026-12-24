/***********************************/

#include <stdio.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/animation.h>
#include <mozzarella/decode.h>
#include <mozzarella/error.h>
#include <mozzarella/file.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Read an entire file into a new arena.
 *
 * @details Rejects empty files and returns a caller-owned arena even when later
 * decoding fails.
 *
 * @param path File path to read.
 * @param out_arena Receives the arena owning the file bytes.
 * @param out_bytes Receives the file bytes.
 * @param out_size Receives the file size in bytes.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on open, seek, read, or empty-file failure.
 */
static b32 file_read(const cstr *path, arena_t **out_arena, u8 **out_bytes,
                     u64 *out_size, string *err) {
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

  i64 end = ftell(file);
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

  *out_arena = scratch;
  *out_bytes = buffer;
  *out_size = size;
  return true;
}

//
//
//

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

  arena_t *scratch = null;
  u8 *buffer = null;
  u64 size = 0;
  if (!file_read(path, &scratch, &buffer, &size, err))
    return false;

  b32 ok = mozzarella_decode(arena, buffer, size, out, err);
  arena_free(scratch);
  return ok;
}

b32 mozzarella_decode_animation_file(const cstr *path, u32 batch_size,
                                     mozzarella_batch_fn on_batch,
                                     void *context, string *err) {
  if (!path) {
    mozzarella_error_set(err, "file path is null");
    return false;
  }

  arena_t *scratch = null;
  u8 *buffer = null;
  u64 size = 0;
  if (!file_read(path, &scratch, &buffer, &size, err))
    return false;

  b32 ok = mozzarella_decode_animation(buffer, size, batch_size, on_batch,
                                       context, err);
  arena_free(scratch);
  return ok;
}
