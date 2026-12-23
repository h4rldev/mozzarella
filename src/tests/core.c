/***********************************/

#include <assert.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/file.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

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

  arena_free(arena);
  return 0;
}
