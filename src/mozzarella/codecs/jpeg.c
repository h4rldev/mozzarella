/***********************************/

#include <limits.h>
#include <stddef.h>

#include <turbojpeg.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/jpeg.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

b32 mozzarella_codec_jpeg_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  if (size > (u64)ULONG_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  tjhandle handle = tjInitDecompress();
  if (!handle) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = false;
  i32 width = 0;
  i32 height = 0;
  i32 subsamp = 0;
  i32 colorspace = 0;
  i32 pitch = 0;

  if (tjDecompressHeader3(handle, bytes, (unsigned long)size, &width, &height,
                          &subsamp, &colorspace) != 0) {
    mozzarella_error_set(err, "invalid JPEG header");
    goto cleanup;
  }

  if (width <= 0 || height <= 0) {
    mozzarella_error_set(err, "invalid JPEG dimensions");
    goto cleanup;
  }

  if (!mozzarella_image_prepare(arena, (u32)width, (u32)height, out, err))
    goto cleanup;

  pitch = width * 4;
  if (tjDecompress2(handle, bytes, (unsigned long)size, out->pixels, width,
                    pitch, height, TJPF_RGBA, TJFLAG_STOPONWARNING) != 0) {
    mozzarella_error_set(err, "invalid JPEG data");
    goto cleanup;
  }

  ok = true;

cleanup:
  tjDestroy(handle);
  if (!ok)
    *out = (mozzarella_image_t){0};
  return ok;
}
