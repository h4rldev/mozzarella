/***********************************/

#include <assert.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/file.h>
#include <mozzarella/limits.h>
#include <mozzarella/probe.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Check whether an image has all fields zeroed.
 *
 * @param image The image to inspect.
 *
 * @return True when pixels is null and width and height are zero.
 */
static b32 image_is_zeroed(const mozzarella_image_t *image) {
  return image->pixels == null && image->width == 0 && image->height == 0;
}

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));

  mozzarella_image_t image = {0};
  string err = {0};

  assert(!mozzarella_decode(arena, null, 1, &image, &err));
  assert(image_is_zeroed(&image));
  assert(err.len > 0);

  err = (string){0};
  image.pixels = (u8 *)1;
  assert(!mozzarella_decode(arena, (const u8 *)"x", 0, &image, &err));
  assert(image_is_zeroed(&image));
  assert(err.len > 0);

  err = (string){0};
  image.pixels = (u8 *)1;
  assert(!mozzarella_decode(arena, (const u8 *)"nope", 4, &image, &err));
  assert(image_is_zeroed(&image));
  assert(err.len > 0);

  assert(!mozzarella_decode(null, (const u8 *)"x", 1, &image, &err));
  assert(image_is_zeroed(&image));

  assert(!mozzarella_decode(arena, (const u8 *)"x", 1, null, &err));
  assert(mozzarella_codec_name(null, 1) == null);
  assert(mozzarella_codec_name((const u8 *)"x", 0) == null);
  assert(mozzarella_codec_name((const u8 *)"nope", 4) == null);

  assert(!mozzarella_image_prepare(arena, 0, 1, &image, &err));
  assert(image_is_zeroed(&image));
  assert(!mozzarella_image_prepare(arena, 1, 0, &image, &err));
  assert(image_is_zeroed(&image));
  assert(!mozzarella_image_prepare(arena, 8000, 8001, &image, &err));
  assert(image_is_zeroed(&image));

  err = (string){0};
  assert(mozzarella_image_prepare(arena, 2, 2, &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2);
  assert(image.height == 2);
  assert(err.len == 0);

  image.pixels = (u8 *)1;
  assert(
      !mozzarella_decode_file(arena, "/definitely/not/here.png", &image, &err));
  assert(image_is_zeroed(&image));

  assert(
      !mozzarella_decode_file(null, "/definitely/not/here.png", &image, &err));
  assert(image_is_zeroed(&image));

  assert(!mozzarella_decode_file(arena, null, &image, &err));
  assert(image_is_zeroed(&image));

  mozzarella_metadata_t meta = {0};
  err = (string){0};
  assert(!mozzarella_probe(null, 1, &meta, &err));
  assert(meta.codec == null && meta.width == 0 && meta.height == 0);
  assert(err.len > 0);

  err = (string){0};
  assert(!mozzarella_probe((const u8 *)"x", 1, null, &err));
  assert(err.len > 0);

  err = (string){0};
  meta.codec = "stale";
  assert(!mozzarella_probe((const u8 *)"nope", 4, &meta, &err));
  assert(meta.codec == null && meta.width == 0 && meta.height == 0);
  assert(err.len > 0);

  err = (string){0};
  meta.codec = "stale";
  assert(!mozzarella_probe((const u8 *)"x", 0, &meta, &err));
  assert(meta.codec == null && err.len > 0);

  static const u8 truncated_qoi[] = {0x71, 0x6f, 0x69, 0x66, 0x00, 0x00, 0x00,
                                     0x01, 0x00, 0x00, 0x00, 0x01, 0x04};
  err = (string){0};
  meta.codec = "stale";
  assert(!mozzarella_probe(truncated_qoi, sizeof(truncated_qoi), &meta, &err));
  assert(meta.codec == null && err.len > 0);

  static const u8 oversized_pam[] = "P7\nWIDTH 8001\nHEIGHT 8001\n"
                                    "DEPTH 1\nMAXVAL 1\nENDHDR\n";
  err = (string){0};
  meta.codec = "stale";
  assert(
      !mozzarella_probe(oversized_pam, sizeof(oversized_pam) - 1, &meta, &err));
  assert(meta.codec == null && err.len > 0);

  arena_free(arena);
  return 0;
}
