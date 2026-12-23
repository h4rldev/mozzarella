/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 fixture[] = {
    0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x18, 0x20, 0x00, 0x00,
    0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff,
};

static const u8 expected[] = {
    255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255,
};

static const u8 rle_fixture[] = {
    0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0x18, 0x20, 0x01, 0x00,
    0x00, 0xff, 0x00, 0xff, 0x00, 0x81, 0xff, 0x00, 0x00,
};

static const u8 rle_expected[] = {
    255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 0, 0, 255, 255,
};

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(fixture, sizeof(fixture)), "tga") == 0);
  assert(mozzarella_decode(arena, fixture, sizeof(fixture), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  assert(memcmp(image.pixels, expected, sizeof(expected)) == 0);

  assert(mozzarella_codec_name(fixture, 18) == null);
  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, fixture, 18, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  mozzarella_image_t rle = {0};
  string rle_err = {0};
  assert(strcmp(mozzarella_codec_name(rle_fixture, sizeof(rle_fixture)),
                "tga") == 0);
  assert(mozzarella_decode(arena, rle_fixture, sizeof(rle_fixture), &rle,
                           &rle_err));
  assert(rle.width == 2 && rle.height == 2);
  assert(memcmp(rle.pixels, rle_expected, sizeof(rle_expected)) == 0);
  assert(mozzarella_codec_name(rle_fixture, sizeof(rle_fixture) - 1) == null);

  arena_free(arena);
  return 0;
}
