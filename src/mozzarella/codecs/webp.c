/***********************************/

#include <webp/decode.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/webp.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

b32 mozzarella_codec_webp_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  i32 width = 0;
  i32 height = 0;
  if (!WebPGetInfo(bytes, (size_t)size, &width, &height)) {
    mozzarella_error_set(err, "invalid WebP data");
    return false;
  }

  if (width <= 0 || height <= 0) {
    mozzarella_error_set(err, "invalid WebP dimensions");
    return false;
  }

  if (!mozzarella_image_prepare(arena, (u32)width, (u32)height, out, err))
    return false;

  u64 pixel_bytes = (u64)width * (u64)height * 4u;
  i32 stride = width * 4;
  if (!WebPDecodeRGBAInto(bytes, size, out->pixels, pixel_bytes, stride)) {
    mozzarella_error_set(err, "invalid WebP data");
    *out = (mozzarella_image_t){0};
    return false;
  }

  return true;
}
