/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

b32 mozzarella_image_prepare(arena_t *arena, u32 width, u32 height,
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

  if (width == 0 || height == 0) {
    mozzarella_error_set(err, "image dimensions must be nonzero");
    return false;
  }

  u64 pixels = (u64)width * (u64)height;
  if (pixels > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "image exceeds pixel limit");
    return false;
  }

  u64 bytes = pixels * 4u;

  out->pixels = arena_alloc(arena, u8, bytes);
  out->width = width;
  out->height = height;

  return true;
}
